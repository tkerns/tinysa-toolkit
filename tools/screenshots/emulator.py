"""Runs the compiled Toolkit firmware (build/tinySA4.elf) in a CPU emulator and catches what it draws.

The menus, pages, fonts, colours and number formats are the firmware's own code. Not emulated are the
radio chips, the touch screen and the ChibiOS threads: calls to the chips return at once, and this class
calls the firmware's functions in the order of the main loop. Nothing here talks to a tinySA.
"""
import os
import re
import shutil
import struct
import subprocess

from PIL import Image
from unicorn import (UC_ARCH_ARM, UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_MODE_MCLASS, UC_MODE_THUMB,
                     Uc, UcError)
from unicorn.arm_const import (UC_ARM_REG_FPEXC, UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0,
                               UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_S0,
                               UC_ARM_REG_SP, UC_CPU_ARM_CORTEX_M4)

W, H = 480, 320
REGS = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
RETURN = 0x0803BFF0                       # unused end of the program flash: reaching it means "returned"
STACK = 0x10001FF0                        # top of the CCM RAM, above the firmware's own data
PROFILES = 0x0803F800                     # flash page of the attenuator profiles (toolkit.c)
RTC = 0x40002800

# Flash, RAM, CCM RAM, peripherals (plain memory that reads back what was written), system registers
MEMORY = ((0x08000000, 0x40000), (0x20000000, 0xA000), (0x10000000, 0x2000), (0x40000000, 0x30000),
          (0x48000000, 0x2000), (0x50000000, 0x1000), (0xE000E000, 0x1000), (0x1FFFF000, 0x1000))

# Functions that talk to a chip: they return 0 without running
CHIPS = re.compile(r'(SI44|si44|SI5351|si5351|ADF4351_|PE43|max2871_|adc_|adc1_|start_SI|stop_SI|'
                   r'start_PE|stop_PE|pwm_)')


def tool(name):
    """A program of the Arm toolchain, found as in scripts/fw-make.sh."""
    root = os.environ.get('TINYSA_TOOLCHAIN',
                          'C:/Tools/arm-gnu-toolchain-11.3.rel1-mingw-w64-i686-arm-none-eabi')
    root = re.sub(r'^/([a-zA-Z])/', r'\1:/', root)
    path = shutil.which('arm-none-eabi-' + name, path=root + '/bin') or shutil.which('arm-none-eabi-' + name)
    if not path:
        raise SystemExit('arm-none-eabi-%s not found: set TINYSA_TOOLCHAIN' % name)
    return path


class Debugger:
    """Asks gdb where a variable is and what a constant is worth, from the debug information."""

    def __init__(self, elf):
        self.p = subprocess.Popen([tool('gdb'), '-nx', '-q', elf], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        self.cache = {}
        self.ask('set pagination off')

    def ask(self, *commands):
        self.p.stdin.write('\n'.join(commands) + '\necho \\n##END##\\n\n')
        self.p.stdin.flush()
        out = []
        for line in self.p.stdout:
            if '##END##' in line:
                return ''.join(out)
            out.append(line)
        raise SystemExit('gdb stopped')

    def number(self, expression):
        if expression not in self.cache:
            out = self.ask('output/d (long long)(%s)' % expression)
            m = re.search(r'(-?\d+)\s*$', out.replace('(gdb)', ''))
            if not m:
                raise SystemExit('gdb does not know "%s": %s' % (expression, out.strip()))
            self.cache[expression] = int(m[1])
        return self.cache[expression]

    def variable(self, name):
        key = '&' + name
        if key not in self.cache:
            kind = self.ask('whatis %s' % name)
            if 'type = ' not in kind:
                raise SystemExit('gdb does not know "%s": %s' % (name, kind.strip()))
            self.cache[key] = (self.number('(unsigned int)&(%s)' % name), self.number('sizeof(%s)' % name),
                               kind.split('type = ')[1].strip().splitlines()[0])
        return self.cache[key]

    def close(self):
        self.p.stdin.close()
        self.p.terminate()


class Program:
    """The ELF file: its contents, function addresses and debug information."""

    def __init__(self, elf):
        self.data = open(elf, 'rb').read()
        self.symbols, self.functions = {}, {}
        for line in subprocess.run([tool('nm'), elf], capture_output=True, text=True, check=True).stdout.splitlines():
            part = line.split()
            if len(part) == 3:
                (self.functions if part[1] in 'tT' else self.symbols).setdefault(part[2], []).append(int(part[0], 16))
        self.debug = Debugger(elf)

    def function(self, name):
        found = self.functions.get(name, [])
        if len(found) != 1:
            raise SystemExit('function %s: %d found in the firmware, 1 expected' % (name, len(found)))
        return found[0] & ~1

    def segments(self):
        offset, = struct.unpack_from('<I', self.data, 28)
        count, = struct.unpack_from('<H', self.data, 44)
        for i in range(count):
            kind, start, address, _, size = struct.unpack_from('<5I', self.data, offset + 32 * i)
            if kind == 1 and size:
                yield address, self.data[start:start + size]


class Firmware:
    """One tinySA just after power-on, with default settings."""

    def __init__(self, program, clock, profiles=(), battery_mv=4100, hardware_adc=186):
        self.p = program
        self.u = u = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M4)
        for address, size in MEMORY:
            u.mem_map(address, size)
        for address, data in program.segments():
            u.mem_write(address, data)
        u.mem_write(0xE000ED88, struct.pack('<I', 0xF << 20))   # the FPU on, as the startup code does
        u.reg_write(UC_ARM_REG_FPEXC, 0x40000000)
        self.screen = [0] * (W * H)
        self.modal = False                # stop when a keypad or message box waits
        self.box = self.waiting = False
        self.invalid = None
        returns = {'adc_vbat_read': battery_mv, 'adc1_single_read': hardware_adc}
        for name in program.functions:
            if name in returns or CHIPS.match(name):
                for address in program.functions[name]:
                    self.replace(address & ~1, lambda *a, r=returns.get(name, 0): r)
        for name, action in (('ili9341_fill', self.lcd_fill), ('ili9341_bulk', self.lcd_bulk),
                             ('ili9341_bulk_continue', self.lcd_bulk),
                             ('ili9341_bulk_finish', lambda *a: 0),
                             ('chThdSleep', self.sleep), ('btn_check', self.wait_input)):
            self.replace(program.function(name), action)
        address = program.function('drawMessageBox')
        u.hook_add(UC_HOOK_CODE, lambda *a: setattr(self, 'box', True), begin=address, end=address)
        u.hook_add(UC_HOOK_MEM_INVALID, self.bad_address)

        bcd = lambda v: v // 10 << 4 | v % 10
        year, month, day, hour, minute = clock
        u.mem_write(RTC, struct.pack('<II', bcd(hour) << 16 | bcd(minute) << 8,
                                     bcd(year % 100) << 16 | 1 << 13 | bcd(month) << 8 | bcd(day)))
        self.call('get_hw_version_text')
        # What main() sets for a ZS405 (hw_if 0) before the first sweep; DEFAULT_IF is a macro in nanovna.h
        first_if = 977_400_000
        self.set({'ULTRA_THRESHOLD': 700_000_000, 'NORMAL_MAX_FREQ': 800_000_000,
                  'ULTRA_MAX_FREQ': 4_350_000_000 + first_if, 'config.frequency_IF1': first_if,
                  'config.direct_start': first_if - 10_000_000, 'config.direct_stop': first_if + 10_000_000})
        self.call('set_freq_boundaries')
        self.call('set_sweep_points', 450)
        self.call('load_LCD_properties')  # the power-on defaults; it calls reset_settings()
        self.write_profiles(profiles)

    # ---- What replaces the hardware -----------------------------------------------------------
    def replace(self, address, action):
        def hook(u, *_):
            args = [u.reg_read(r) for r in REGS]
            result = action(*[a - (1 << 32) if a >> 31 else a for a in args])
            u.reg_write(UC_ARM_REG_R0, (result or 0) & 0xFFFFFFFF)
            u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))
        self.u.hook_add(UC_HOOK_CODE, hook, begin=address, end=address)

    def bad_address(self, u, access, address, *_):
        self.invalid = 'address %08x used at %08x' % (address, u.reg_read(UC_ARM_REG_PC))
        return False

    def lcd(self, x, y, w, h, pixels):
        # Upstream's keypad fills 4 lines past the bottom edge: cut off, as on the display
        if x < 0 or y < 0 or x + w > W:
            raise SystemExit('drawing outside the screen: %d,%d size %d x %d' % (x, y, w, h))
        for r in range(min(h, H - y)):
            self.screen[(y + r) * W + x:(y + r) * W + x + w] = pixels[r * w:r * w + w]

    def lcd_fill(self, x, y, w, h):
        colour, = struct.unpack('<H', self.u.mem_read(self.p.symbols['background_color'][0], 2))
        self.lcd(x, y, w, h, [colour] * (w * h))

    def lcd_bulk(self, x, y, w, h):
        data = self.u.mem_read(self.p.symbols['spi_buffer'][0], w * h * 2)
        self.lcd(x, y, w, h, struct.unpack('<%dH' % (w * h), data))

    def sleep(self, *_):
        if self.modal and self.box:
            self.stop_waiting()

    def wait_input(self, *_):
        if self.modal:
            self.stop_waiting()
        return 0

    def stop_waiting(self):
        self.waiting = True
        self.u.emu_stop()

    # ---- Calling the firmware -----------------------------------------------------------------
    def call(self, name, *args, modal=False):
        """Run one function until it returns, or with modal until it waits for a touch.

        Whole numbers go to r0-r3 (a tuple is one 64-bit number in two registers), a float to s0.
        """
        u, r = self.u, 0
        for a in args:
            if isinstance(a, float):
                u.reg_write(UC_ARM_REG_S0, struct.unpack('<I', struct.pack('<f', a))[0])
                continue
            for v in (a if isinstance(a, tuple) else (a,)):
                u.reg_write(REGS[r], v & 0xFFFFFFFF)
                r += 1
        u.reg_write(UC_ARM_REG_SP, STACK)
        u.reg_write(UC_ARM_REG_LR, RETURN | 1)
        self.modal, self.box, self.waiting = modal, False, False
        try:
            u.emu_start(self.p.function(name) | 1, RETURN, timeout=20_000_000)
        except UcError as e:
            raise SystemExit('%s: %s, %s' % (name, e, self.invalid))
        if modal != self.waiting or (not modal and u.reg_read(UC_ARM_REG_PC) != RETURN):
            raise SystemExit('%s: %s (at %08x)' % (name, 'nothing waits for a touch' if modal
                             else 'did not return', u.reg_read(UC_ARM_REG_PC)))
        return u.reg_read(UC_ARM_REG_R0) | u.reg_read(UC_ARM_REG_R1) << 32

    def set(self, values):
        """Write variables by name: a number, a string (char array) or the name of a constant."""
        for name, value in values.items():
            address, size, kind = self.p.debug.variable(name)
            if isinstance(value, str) and kind.startswith('char ['):
                data = value.encode('ascii').ljust(size, b'\0')
                if len(data) > size - (len(value) == size):
                    raise SystemExit('%s: "%s" is too long' % (name, value))
            elif kind == 'float':
                data = struct.pack('<f', value)
            else:
                value = self.p.debug.number(value) if isinstance(value, str) else int(value)
                data = value.to_bytes(size, 'little', signed=value < 0)
            self.u.mem_write(address, data)

    def get(self, name):
        address, size, kind = self.p.debug.variable(name)
        data = bytes(self.u.mem_read(address, size))
        return struct.unpack('<f', data)[0] if kind == 'float' else int.from_bytes(data, 'little')

    def write_profiles(self, profiles):
        """The flash page Attenuator Profiles reads: as if they were saved on the device."""
        if not profiles:
            return
        self.set({'tkp.p[%d].%s' % (k, f): v for k, (name, loss) in enumerate(profiles)
                  for f, v in (('name', name), ('loss', float(loss)))})
        address, size, _ = self.p.debug.variable('tkp')
        self.set({'tkp.magic': 0x31504B54, 'tkp.version': 1, 'tkp.size': size})
        field, _, _ = self.p.debug.variable('tkp.checksum')
        self.set({'tkp.checksum': self.call('checksum', address, field - address) & 0xFFFFFFFF})
        self.u.mem_write(PROFILES, bytes(self.u.mem_read(address, size)))

    # ---- As a user would -----------------------------------------------------------------------
    def press(self, *items):
        """Touch menu buttons one after the other: 1 is the first below the title."""
        for item in items:
            self.call('menu_invoke', item)
            self.loop()

    def press_waiting(self, item):
        """Touch a button that opens a keypad or a message box, and stop when it waits."""
        self.call('menu_invoke', item, modal=True)

    def loop(self, sweep=False):
        """The drawing part of the main loop (main.c), after a finished sweep or without one."""
        if sweep:
            self.set({'setting._traces': self.get('setting._traces') | self.get('enable_after_complete'),
                      'enable_after_complete': 0})
            self.call('plot_into_index', self.p.symbols['measured'][0])
            self.set({'redraw_request': 0xFFFF})
        self.call('toolkit_process', 0)   # 0: the example readings are not analysed
        self.call('draw_all', int(sweep))

    def image(self):
        out = Image.new('RGB', (W, H))
        pixels = []
        for c in self.screen:             # RGB565, high byte first
            c = (c >> 8 | c << 8) & 0xFFFF
            pixels.append(((c >> 11) * 255 // 31, (c >> 5 & 63) * 255 // 63, (c & 31) * 255 // 31))
        out.putdata(pixels)
        return out
