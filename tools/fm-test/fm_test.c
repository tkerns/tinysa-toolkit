// Makes the calculation of toolkit_fm.c callable from test.py. Not part of the firmware.
#include "../../toolkit_fm.c"

fm_cal_t   test_cal;
fm_side_t  test_side[2];
fm_value_t test_value;
int        test_change;
float      test_sweep[450];

int  test_calibrate(int span)          { return fm_calibrate(&test_cal, test_sweep, 450, span); }
void test_clear(void)                  { fm_clear(&test_side[0]); fm_clear(&test_side[1]); }
void test_add(int side)                { fm_add_sweep(&test_side[side], test_sweep, 450); }
int  test_one_side(int side, int change) { return fm_one_side(&test_cal, side, &test_side[side], change, &test_value); }
int  test_result(void)                 { return fm_result(&test_cal, test_side, &test_value, &test_change); }
int  test_confirm(void)                { return fm_confirm(&test_cal, test_side, &test_value, &test_change); }
