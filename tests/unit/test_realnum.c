/*
 * test_realnum.c - the ND-500 double and the literal routine (src/planc/fe/realnum.c) against what
 * the real PLANC-500 G wrote and what nd500x (with the Table 13 fix of 2026-10-19) computed.
 *
 * Every row of the tables is a measurement, none is worked out by the code under test:
 *   - literal_f / literal_d: the operand the real compiler wrote for the literal in
 *     tests/oracle/real RL14 to RL19 and RL24 (docs/measurements/real-literals-2026-10-19.md).
 *     A whole number it wrote as an integer operand is here as the float word of that number.
 *   - start_f / start_d: the DATA words of the start values in RL20, RL21, RL25 and RL27.
 *   - arith: D MUL2 / D ADD2 / D DIV2 run on nd500x with --debug; the rows are operands and
 *     the 64-bit result. 0 = MUL2, 1 = ADD2, 2 = DIV2.
 */
#include "ptest.h"
#include "realnum.h"

typedef struct
{
    const char *text;
    uint32_t hi;
    uint32_t lo; /* only the D tables */
} lit_row;

typedef struct
{
    int op;
    uint32_t ahi;
    uint32_t alo;
    uint32_t bhi;
    uint32_t blo;
    uint32_t rhi;
    uint32_t rlo;
} op_row;

/* the literal in code: the top 32 bits of the double */
static const lit_row literal_f[] = {
    {"0.0", 0x00000000U, 0U},
    {"1.0", 0x40400000U, 0U},
    {"2.0", 0x40800000U, 0U},
    {"1.5", 0x40600000U, 0U},
    {"2.5", 0x40900000U, 0U},
    {"0.5", 0x40000000U, 0U},
    {"0.25", 0x3FC00000U, 0U},
    {"3.0", 0x40A00000U, 0U},
    {"10.0", 0x41100000U, 0U},
    {"100.0", 0x41E40000U, 0U},
    {"-1.0", 0xC0400000U, 0U},
    {"-1.5", 0xC0600000U, 0U},
    {"0.1", 0x3F666666U, 0U},
    {"3.14159", 0x40A487E7U, 0U},
    {"1.0E0", 0x40400000U, 0U},
    {"1.0E2", 0x41E40000U, 0U},
    {"1.0E-2", 0x3E91EB85U, 0U},
    {"123.456", 0x41FB74BCU, 0U},
    {"7.0", 0x40F00000U, 0U},
    {"9.0", 0x41080000U, 0U},
    {"12.0", 0x41200000U, 0U},
    {"25.0", 0x41640000U, 0U},
    {"99.0", 0x41E30000U, 0U},
    {"255.0", 0x423F8000U, 0U},
    {"1000.0", 0x42BD0000U, 0U},
    {"1000.5", 0x42BD1000U, 0U},
    {"12345.678", 0x43A0735BU, 0U},
    {"1.0E1", 0x41100000U, 0U},
    {"1.5E1", 0x41380000U, 0U},
    {"1.2E3", 0x42CB0000U, 0U},
    {"5E2", 0x427D0000U, 0U},
    {"7E0", 0x40F00000U, 0U},
    {"7.", 0x40F00000U, 0U},
    {"1.0E10", 0x488A817CU, 0U},
    {"1.0E-10", 0x37EDF37FU, 0U},
    {"1.0E30", 0x5924F964U, 0U},
    {"0.000123", 0x3D007CC7U, 0U},
    {"65536.7", 0x4440002CU, 0U},
    {"8.0", 0x41000000U, 0x00000000U}, /* D */
    {"1.5", 0x40600000U, 0x00000000U}, /* D */
    {"2.5E2", 0x423D0000U, 0x00000000U}, /* D */
    {"3.14159265358979", 0x40A487EDU, 0x5110B444U}, /* D */
    {"63.0", 0x41BE0000U, 0U},
    {"64.0", 0x41C00000U, 0U},
    {"127.0", 0x41FF0000U, 0U},
    {"128.0", 0x42000000U, 0U},
    {"255.0", 0x423F8000U, 0U},
    {"256.0", 0x42400000U, 0U},
    {"32767.0", 0x43FFFF00U, 0U},
    {"32768.0", 0x44000000U, 0U},
    {"65535.0", 0x443FFF80U, 0U},
    {"65536.0", 0x44400000U, 0U},
    {"100000.0", 0x4461A800U, 0U},
    {"8388607.0", 0x45FFFFFFU, 0U},
    {"8388608.0", 0x46000000U, 0U},
    {"16777215.0", 0x463FFFFFU, 0U},
    {"16777216.0", 0x46400000U, 0U},
    {"16777217.0", 0x46400000U, 0U},
    {"2147483647.0", 0x47FFFFFFU, 0U},
    {"2147483648.0", 0x48000000U, 0U},
    {"4294967296.0", 0x48400000U, 0U},
    {"-0.0", 0x00000000U, 0U},
    {"-63.0", 0xC1BE0000U, 0U},
    {"-64.0", 0xC1C00000U, 0U},
    {"-65.0", 0xC1C10000U, 0U},
    {"-128.0", 0xC2000000U, 0U},
    {"-129.0", 0xC2008000U, 0U},
    {"-32768.0", 0xC4000000U, 0U},
    {"-32769.0", 0xC4000080U, 0U},
    {"-2147483648.0", 0xC8000000U, 0U},
    {"-2147483649.0", 0xC8000000U, 0U},
    {"0.001", 0x3DC18937U, 0U},
    {"0.01", 0x3E91EB85U, 0U},
    {"0.2", 0x3FA66666U, 0U},
    {"0.3", 0x3FCCCCCCU, 0U},
    {"0.7", 0x40199999U, 0U},
    {"0.9", 0x40333333U, 0U},
    {"0.125", 0x3F800000U, 0U},
    {"1.25", 0x40500000U, 0U},
    {"2.75", 0x40980000U, 0U},
    {"9.99", 0x410FEB85U, 0U},
    {"99.99", 0x41E3FD70U, 0U},
    {"0.333333", 0x3FD5554FU, 0U},
    {"1.1", 0x40466666U, 0U},
    {"2.2", 0x40866666U, 0U},
    {"3.3", 0x40A99999U, 0U},
    {"4.4", 0x40C66666U, 0U},
    {"5.5", 0x40D80000U, 0U},
    {"6.6", 0x40E99999U, 0U},
    {"7.7", 0x40FB3333U, 0U},
    {"-0.1", 0xBF666666U, 0U},
    {"-0.5", 0xC0000000U, 0U},
    {"-3.14159", 0xC0A487E7U, 0U},
    {"-123.456", 0xC1FB74BCU, 0U},
    {"8388607.5", 0x45FFFFFFU, 0U},
    {"8388608.5", 0x46000000U, 0U},
    {"16777216.5", 0x46400000U, 0U},
    {"0.00000001", 0x3995E63BU, 0U},
    {"1.00000001", 0x40400000U, 0U},
    {"1.0000001", 0x40400000U, 0U},
    {"1.00000012", 0x40400000U, 0U},
    {"0.9999999", 0x403FFFFFU, 0U},
    {"33554431.5", 0x467FFFFFU, 0U},
    {"1E1", 0x41100000U, 0U},
    {"1E5", 0x4461A800U, 0U},
    {"1E10", 0x488A817CU, 0U},
    {"1E38", 0x5FCB3B4CU, 0U},
    {"1E-5", 0x3C13E2D6U, 0U},
    {"1.5E-3", 0x3DE24DD2U, 0U},
    {"1.0e5", 0x4461A800U, 0U},
    {"2.5e-2", 0x3EE66666U, 0U},
    {"9.99E37", 0x5FCB280AU, 0U},
    {"1.0E75", 0x7E86BF5BU, 0U},
    {"1.0E76", 0x7F586F32U, 0U},
    {"123456789.0", 0x46F5BCD1U, 0U},
    {"1.23456789E8", 0x46F5BCD1U, 0U},
    {"-1.5E3", 0xC2DDC000U, 0U},
    {"-2.5E-4", 0xBD418937U, 0U},
    {"3.14159265358979", 0x40A487EDU, 0U},
    {"0.3333333333333333333", 0x3FD55555U, 0U},
    {"12345678901234567890.0", 0x4D97B8A8U, 0U},
    {"1.00000000000000000001", 0x40400000U, 0U},
    {"0.000000000000000000000000001", 0x00000000U, 0U},
    {"5.8E76", 0x7FFFFFFFU, 0U},
    {"8.6E-76", 0x02160000U, 0U},
    {"1.0E-76", 0x01500000U, 0U},
    {"31.0", 0x417C0000U, 0U},
    {"32.0", 0x41800000U, 0U},
    {"-2.0", 0xC0800000U, 0U},
    {"-31.0", 0xC17C0000U, 0U},
    {"-32.0", 0xC1800000U, 0U},
    {"-33.0", 0xC1820000U, 0U},
    {"-34.0", 0xC1840000U, 0U},
    {"126.0", 0x41FE0000U, 0U},
    {"-127.0", 0xC1FF0000U, 0U},
    {"32766.0", 0x43FFFE00U, 0U},
    {"-32767.0", 0xC3FFFF00U, 0U},
    {"32767.5", 0x43FFFF80U, 0U},
    {"-32767.5", 0xC3FFFF80U, 0U},
    {"0.99999994", 0x403FFFFFU, 0U},
    {"1.9999999", 0x407FFFFFU, 0U},
    {"2.0000001", 0x40800000U, 0U},
    {"3.0000002", 0x40A00000U, 0U},
    {"1.0000001", 0x40400000U, 0U},
    {"1.00000012", 0x40400000U, 0U},
    {"1.000000119", 0x40400000U, 0U},
    {"31.9999999", 0x417FFFFFU, 0U},
    {"32767.9999", 0x43FFFFFFU, 0U},
    {"0.00000000000000001", 0x00000000U, 0U},
    {"0.0000000000000001", 0x32F34ACAU, 0U},
    {"12345678901234567.0", 0x4D97B8A8U, 0U},
    {"123456789012345678.0", 0x4D97B8A8U, 0U},
    {"0.0000000000000000123456", 0x00000000U, 0U},
    {"0.000000000000000123456", 0x32F34ACAU, 0U},
    {"00000000000000001.5", 0x40400000U, 0U},
    {"000000000000000001.5", 0x00000000U, 0U},
};

/* the same literal for a REAL8 target: the whole double */
static const lit_row literal_d[] = {
    {"0.0", 0x00000000U, 0x00000000U},
    {"1.0", 0x40400000U, 0x00000000U},
    {"63.0", 0x41BE0000U, 0x00000000U},
    {"64.0", 0x41C00000U, 0x00000000U},
    {"255.0", 0x423F8000U, 0x00000000U},
    {"32768.0", 0x44000000U, 0x00000000U},
    {"100000.0", 0x4461A800U, 0x00000000U},
    {"2147483648.0", 0x48000000U, 0x00000000U},
    {"-1.0", 0xC0400000U, 0x00000000U},
    {"-100.0", 0xC1E40000U, 0x00000000U},
    {"0.5", 0x40000000U, 0x00000000U},
    {"0.1", 0x3F666666U, 0x66666666U},
    {"0.2", 0x3FA66666U, 0x66666666U},
    {"3.14159", 0x40A487E7U, 0xC06E19B9U},
    {"-2.5", 0xC0900000U, 0x00000000U},
    {"123.456", 0x41FB74BCU, 0x6A7EF9DBU},
    {"1.0E10", 0x488A817CU, 0x80000000U},
    {"1.0E-10", 0x37EDF37FU, 0x675EF6EBU},
    {"1.0E30", 0x5924F964U, 0xE68233A6U},
    {"1.0E76", 0x7F586F32U, 0x9C466456U},
    {"1.5E3", 0x42DDC000U, 0x00000000U},
    {"3.14159265358979", 0x40A487EDU, 0x5110B444U},
    {"0.3333333333333333333", 0x3FD55555U, 0x55555553U},
    {"12345678901234567890.0", 0x4D97B8A8U, 0xBAD6970EU},
    {"123456789.123456789", 0x46F5BCD1U, 0x51F9ADD1U},
    {"1.00000000000000000001", 0x40400000U, 0x00000000U},
    {"-0.7", 0xC0199999U, 0x9999999AU},
};

/* the start value of a REAL: the double rounded to 32 bits */
static const lit_row start_f[] = {
    {"1.5", 0x40600000U, 0x00000000U},
    {"2.0", 0x40800000U, 0x00000000U},
    {"0.0", 0x00000000U, 0x00000000U},
    {"-3.25", 0xC0A80000U, 0x00000000U},
    {"100.0", 0x41E40000U, 0x00000000U},
    {"1.0E10", 0x488A817CU, 0x00000000U},
    {"0.1", 0x3F666666U, 0x00000000U},
    {"3.14159", 0x40A487E8U, 0x00000000U},
    {"-7.0", 0xC0F00000U, 0x00000000U},
    {"40000.0", 0x440E2000U, 0x00000000U},
    {"1E3", 0x42BD0000U, 0x00000000U},
    {"2.5E-3", 0x3E11EB85U, 0x00000000U},
    {"1.5", 0x40600000U, 0x00000000U},
    {"2.0", 0x40800000U, 0x00000000U},
    {"-0.5", 0xC0000000U, 0x00000000U},
    {"10.0", 0x41100000U, 0x00000000U},
    {"3.14159", 0x40A487E8U, 0x00000000U},
    {"0.0", 0x00000000U, 0x00000000U},
    {"8388608.5", 0x46000000U, 0x00000000U},
    {"8388609.5", 0x46000001U, 0x00000000U},
    {"16777217.0", 0x46400000U, 0x00000000U},
    {"16777219.0", 0x46400001U, 0x00000000U},
    {"33554434.0", 0x46800000U, 0x00000000U},
    {"33554438.0", 0x46800001U, 0x00000000U},
    {"8388608.75", 0x46000000U, 0x00000000U},
    {"8388608.25", 0x46000000U, 0x00000000U},
    {"-8388608.5", 0xC6000000U, 0x00000000U},
    {"-8388609.5", 0xC6000001U, 0x00000000U},
    {"1.00000001", 0x40400000U, 0x00000000U},
    {"1.0000001", 0x40400000U, 0x00000000U},
    {"3.14159", 0x40A487E8U, 0x00000000U},
    {"123.456", 0x41FB74BCU, 0x00000000U},
    {"0.1", 0x3F666666U, 0x00000000U},
    {"1.0E-10", 0x37EDF37FU, 0x00000000U},
    {"1.0E30", 0x5924F965U, 0x00000000U},
    {"17.0", 0x41440000U, 0x00000000U},
    {"-0.3", 0xBFCCCCCDU, 0x00000000U},
    {"5.8E76", 0x80000000U, 0x00000000U},
    {"1.0E-76", 0x01500000U, 0x00000000U},
    {"12345678901234567890.0", 0x4D97B8A9U, 0x00000000U},
    {"0.000000000000000000001", 0x00000000U, 0x00000000U},
    {"8388609.0", 0x46000000U, 0x00000000U},
    {"8388611.0", 0x46000002U, 0x00000000U},
    {"-8388609.0", 0xC6000000U, 0x00000000U},
    {"-8388611.0", 0xC6000002U, 0x00000000U},
    {"16777218.0", 0x46400000U, 0x00000000U},
    {"16777222.0", 0x46400002U, 0x00000000U},
    {"8388609.5", 0x46000001U, 0x00000000U},
    {"8388608.5", 0x46000000U, 0x00000000U},
    {"8388610.5", 0x46000001U, 0x00000000U},
    {"8388610.9", 0x46000001U, 0x00000000U},
    {"8388611.1", 0x46000002U, 0x00000000U},
    {"33554436.0", 0x46800000U, 0x00000000U},
    {"0.5000000298023224", 0x40000000U, 0x00000000U},
    {"0.50000008940696716", 0x40000001U, 0x00000000U},
    {"1.00000011920928955", 0x40400000U, 0x00000000U},
};

/* the start value of a REAL8: the whole double */
static const lit_row start_d[] = {
    {"8388609.0", 0x46000000U, 0x80000000U},
    {"1.00000011920928955", 0x40400000U, 0x7FFFFFFFU},
    {"1.5", 0x40600000U, 0x00000000U},
    {"2.0", 0x40800000U, 0x00000000U},
    {"0.0", 0x00000000U, 0x00000000U},
    {"-3.25", 0xC0A80000U, 0x00000000U},
    {"100000.0", 0x4461A800U, 0x00000000U},
    {"1.0E30", 0x5924F964U, 0xE68233A6U},
    {"0.1", 0x3F666666U, 0x66666666U},
    {"3.14159265358979", 0x40A487EDU, 0x5110B444U},
    {"1.5", 0x40600000U, 0x00000000U},
    {"2.0", 0x40800000U, 0x00000000U},
    {"-0.5", 0xC0000000U, 0x00000000U},
};

static const op_row arith[] = {
    {2, 0x44CCB2F0U, 0x00000000U, 0x4461A800U, 0x00000000U, 0x40A487E7U, 0xC06E19B9U},
    {2, 0x40400000U, 0x00000000U, 0x40A00000U, 0x00000000U, 0x3FD55555U, 0x55555555U},
    {2, 0x40800000U, 0x00000000U, 0x40A00000U, 0x00000000U, 0x40155555U, 0x55555555U},
    {2, 0x40F00000U, 0x00000000U, 0x41100000U, 0x00000000U, 0x40199999U, 0x9999999AU},
    {2, 0x40400000U, 0x00000000U, 0x41100000U, 0x00000000U, 0x3F666666U, 0x66666666U},
    {2, 0x40400000U, 0x00000000U, 0x41E40000U, 0x00000000U, 0x3E91EB85U, 0x1EB851ECU},
    {2, 0x44789000U, 0x00000000U, 0x42BD0000U, 0x00000000U, 0x41FB74BCU, 0x6A7EF9DBU},
    {2, 0x40D00000U, 0x00000000U, 0x453A1200U, 0x00000000U, 0x3BD3E2D6U, 0x238DA3C2U},
    {2, 0x454B5A1CU, 0x00000000U, 0x460C4B40U, 0x00000000U, 0x3F7E6B6EU, 0xE3E369C7U},
    {2, 0x46DF5E0FU, 0xF0000000U, 0x46DF5E10U, 0x00000000U, 0x403FFFFFU, 0xEA86711EU},
    {2, 0x4752E6B4U, 0x3C000000U, 0x42BD0000U, 0x00000000U, 0x44D4E40CU, 0x872B020CU},
    {2, 0x47651327U, 0x10000000U, 0x41100000U, 0x00000000U, 0x4690DC1FU, 0x40000000U},
    {2, 0x46CA2CBCU, 0xD0000000U, 0x47B73594U, 0x00000000U, 0x3F4FA500U, 0x6ED48DD0U},
    {2, 0x46E063A0U, 0x50000000U, 0x453A1200U, 0x00000000U, 0x41E51244U, 0xFA05143CU},
    {2, 0x478A98CCU, 0x30000000U, 0x41100000U, 0x00000000U, 0x46B75AE0U, 0x4CCCCCCDU},
    {2, 0x47B4712EU, 0xCC000000U, 0x47B73594U, 0x00000000U, 0x403D075DU, 0xC69E7941U},
    {2, 0x472DECEBU, 0xA0000000U, 0x41100000U, 0x00000000U, 0x4657F0BCU, 0x80000000U},
    {2, 0x46D8028DU, 0x70000000U, 0x460C4B40U, 0x00000000U, 0x4109D3FFU, 0x4E2958BFU},
    {2, 0x476B0D54U, 0x9C000000U, 0x41E40000U, 0x00000000U, 0x45C48369U, 0x5999999AU},
    {2, 0x473B382EU, 0x50000000U, 0x41E40000U, 0x00000000U, 0x458EDC46U, 0x9999999AU},
    {2, 0x478688B7U, 0x68000000U, 0x460C4B40U, 0x00000000U, 0x41B65624U, 0xA77F356AU},
    {2, 0x46B90EEDU, 0xC0000000U, 0x41E40000U, 0x00000000U, 0x450D7A31U, 0xC28F5C29U},
    {2, 0x47324C60U, 0xB8000000U, 0x41100000U, 0x00000000U, 0x465B704DU, 0x60000000U},
    {2, 0x4789DE82U, 0x68000000U, 0x460C4B40U, 0x00000000U, 0x41BBEE91U, 0xF12EABE5U},
    {2, 0x46A58F15U, 0x00000000U, 0x438E2000U, 0x00000000U, 0x43533272U, 0xB020C49CU},
    {2, 0x469F66BDU, 0xA0000000U, 0x47B73594U, 0x00000000U, 0x3F266FB7U, 0xDA07AF07U},
    {2, 0x47ADE24BU, 0x66000000U, 0x42BD0000U, 0x00000000U, 0x4530856BU, 0xED916873U},
    {2, 0x474A23D5U, 0x98000000U, 0x460C4B40U, 0x00000000U, 0x417C62E0U, 0xC82C541CU},
    {2, 0x4709DBCDU, 0x50000000U, 0x47B73594U, 0x00000000U, 0x3F8F4E19U, 0x0A09909AU},
    {2, 0x46F89E87U, 0x10000000U, 0x4461A800U, 0x00000000U, 0x42CF0C8DU, 0x4562E0A0U},
    {2, 0x4787B682U, 0xAE000000U, 0x42BD0000U, 0x00000000U, 0x45096F1DU, 0x5E353F7DU},
    {2, 0x46E9876FU, 0x90000000U, 0x438E2000U, 0x00000000U, 0x4396730BU, 0x851EB852U},
    {2, 0x475F5572U, 0x04000000U, 0x41E40000U, 0x00000000U, 0x45BA06F8U, 0x570A3D71U},
    {2, 0x47861C7DU, 0x96000000U, 0x41E40000U, 0x00000000U, 0x45D9BE11U, 0x63D70A3DU},
    {2, 0x47883D38U, 0x62000000U, 0x41100000U, 0x00000000U, 0x46B39527U, 0x03333333U},
    {2, 0x478F3BB4U, 0xDA000000U, 0x438E2000U, 0x00000000U, 0x4440E869U, 0x8E219653U},
    {2, 0x477F1505U, 0x28000000U, 0x47B73594U, 0x00000000U, 0x40043A08U, 0x3DD5E843U},
    {2, 0x476D76B0U, 0x80000000U, 0x453A1200U, 0x00000000U, 0x4272C7EBU, 0x6BF444E1U},
    {2, 0x477731AFU, 0x14000000U, 0x46DF5E10U, 0x00000000U, 0x40CFFD62U, 0xFA204215U},
    {2, 0x475C90A9U, 0x5C000000U, 0x4461A800U, 0x00000000U, 0x433953B0U, 0x307F23CDU},
    {2, 0x43AC7E1BU, 0x26E37A76U, 0x4348241AU, 0x27FA0F37U, 0x40A03FD5U, 0x40C864A9U},
    {0, 0x43AC7E1BU, 0x26E37A76U, 0x4348241AU, 0x27FA0F37U, 0x46BA4B11U, 0xD2059077U},
    {1, 0x43AC7E1BU, 0x26E37A76U, 0x4348241AU, 0x27FA0F37U, 0x43C84814U, 0x1D704109U},
    {2, 0x434F6325U, 0x414EF1DBU, 0x42FFD214U, 0x0A412AB6U, 0x408F7FAAU, 0xB055323AU},
    {0, 0x434F6325U, 0x414EF1DBU, 0x42FFD214U, 0x0A412AB6U, 0x460F46AAU, 0x0DC57570U},
    {1, 0x434F6325U, 0x414EF1DBU, 0x42FFD214U, 0x0A412AB6U, 0x436F57AAU, 0x43DF3C88U},
    {2, 0x43BB6843U, 0x47DC6F80U, 0x432D58FAU, 0x302339A8U, 0x40C83A9FU, 0xE437644CU},
    {0, 0x43BB6843U, 0x47DC6F80U, 0x432D58FAU, 0x302339A8U, 0x46A96C92U, 0x2F7F962EU},
    {1, 0x43BB6843U, 0x47DC6F80U, 0x432D58FAU, 0x302339A8U, 0x43CB5F40U, 0xE9F29EF5U},
    {2, 0x44C5A17BU, 0xD368A5EAU, 0x441798A4U, 0xA83425CAU, 0x40E5BF7AU, 0xEEE96EFAU},
    {0, 0x44C5A17BU, 0xD368A5EAU, 0x441798A4U, 0xA83425CAU, 0x489F4D96U, 0xFE46492DU},
    {1, 0x44C5A17BU, 0xD368A5EAU, 0x441798A4U, 0xA83425CAU, 0x44D09490U, 0x686F2AA3U},
    {2, 0x43FDD441U, 0x3F8DB917U, 0x4382E1A3U, 0xB982976BU, 0x40B8687AU, 0x1A5B85F7U},
    {0, 0x43FDD441U, 0x3F8DB917U, 0x4382E1A3U, 0xB982976BU, 0x4741BF41U, 0xB21F0837U},
    {1, 0x43FDD441U, 0x3F8DB917U, 0x4382E1A3U, 0xB982976BU, 0x440FA289U, 0x8E278266U},
    {2, 0x444D2DD4U, 0x037BB495U, 0x43E74130U, 0xDECC6A90U, 0x409FACDCU, 0xD5BA1B0CU},
    {0, 0x444D2DD4U, 0x037BB495U, 0x43E74130U, 0xDECC6A90U, 0x47FC845EU, 0xAFFB1CE1U},
    {1, 0x444D2DD4U, 0x037BB495U, 0x43E74130U, 0xDECC6A90U, 0x4466FE20U, 0x3B2ECF39U},
    {2, 0x43C9F6DEU, 0x8A2D9952U, 0x43ADCBC6U, 0xF53D7A36U, 0x40563A3DU, 0x3CC97D01U},
    {0, 0x43C9F6DEU, 0x8A2D9952U, 0x43ADCBC6U, 0xF53D7A36U, 0x473EE3F3U, 0xFC6085B1U},
    {1, 0x43C9F6DEU, 0x8A2D9952U, 0x43ADCBC6U, 0xF53D7A36U, 0x44006E61U, 0x02662B36U},
    {2, 0x43BF0A77U, 0xDB752A04U, 0x43F66E29U, 0x7A672B1FU, 0x4004A736U, 0x38528DBCU},
    {0, 0x43BF0A77U, 0xDB752A04U, 0x43F66E29U, 0x7A672B1FU, 0x47758AFCU, 0xA8275F2DU},
    {1, 0x43BF0A77U, 0xDB752A04U, 0x43F66E29U, 0x7A672B1FU, 0x441AF9B2U, 0xB410E010U},
    {2, 0x42102D69U, 0x4B478032U, 0x446D0BE4U, 0xCCC0681DU, 0x3DDE1CF7U, 0x48ACCC14U},
    {0, 0x42102D69U, 0x4B478032U, 0x446D0BE4U, 0xCCC0681DU, 0x46444E1EU, 0xE24BCE8CU},
    {1, 0x42102D69U, 0x4B478032U, 0x446D0BE4U, 0xCCC0681DU, 0x446D33FBU, 0x81660BDDU},
    {2, 0x43BDCEE2U, 0x8E0315C3U, 0x43EC0BE0U, 0x9E95A02FU, 0x400A855DU, 0xAE81076EU},
    {0, 0x43BDCEE2U, 0x8E0315C3U, 0x43EC0BE0U, 0x9E95A02FU, 0x476A323BU, 0xB535B712U},
    {1, 0x43BDCEE2U, 0x8E0315C3U, 0x43EC0BE0U, 0x9E95A02FU, 0x441579A8U, 0xF2CB9588U},
    {2, 0x435282BCU, 0x1C77F545U, 0x437A2F07U, 0xD0939DF5U, 0x4016703CU, 0x74C0BF45U},
    {0, 0x435282BCU, 0x1C77F545U, 0x437A2F07U, 0xD0939DF5U, 0x468EC2ECU, 0x55CEAD05U},
    {1, 0x435282BCU, 0x1C77F545U, 0x437A2F07U, 0xD0939DF5U, 0x43A658E1U, 0xF685C99DU},
    {2, 0x45C1BB90U, 0x58806533U, 0x43E02D60U, 0xC0F519DDU, 0x42177B66U, 0x72BE23ABU},
    {0, 0x45C1BB90U, 0x58806533U, 0x43E02D60U, 0xC0F519DDU, 0x4962C7F3U, 0xC5C5C473U},
    {1, 0x45C1BB90U, 0x58806533U, 0x43E02D60U, 0xC0F519DDU, 0x45C21BBDU, 0xB9415A4DU},
    {2, 0x44AD6678U, 0xAF2F860CU, 0x438B1951U, 0x6AC211A4U, 0x415D3B62U, 0x08B77371U},
    {0, 0x44AD6678U, 0xAF2F860CU, 0x438B1951U, 0x6AC211A4U, 0x48002FAEU, 0x504F2903U},
    {1, 0x44AD6678U, 0xAF2F860CU, 0x438B1951U, 0x6AC211A4U, 0x44B2180DU, 0xC5DBA726U},
    {2, 0x43BA016FU, 0x0569D22DU, 0x4343600DU, 0x4A07A0DEU, 0x40B3E4C6U, 0x7D47E08EU},
    {0, 0x43BA016FU, 0x0569D22DU, 0x4343600DU, 0x4A07A0DEU, 0x46C0384DU, 0xDACED387U},
    {1, 0x43BA016FU, 0x0569D22DU, 0x4343600DU, 0x4A07A0DEU, 0x43CDD8BAU, 0xD536D14EU},
    {2, 0x445B832FU, 0xE902EE7EU, 0x434C35D2U, 0x06CE4F27U, 0x414CD9BCU, 0x20822A8AU},
    {0, 0x445B832FU, 0xE902EE7EU, 0x434C35D2U, 0x06CE4F27U, 0x476CF8BDU, 0xD890F223U},
    {1, 0x445B832FU, 0xE902EE7EU, 0x434C35D2U, 0x06CE4F27U, 0x4460468DU, 0x096FD370U},
    {2, 0x43E8E9FBU, 0x4AFD832FU, 0x43105674U, 0x9D993DAEU, 0x41139410U, 0x0903FFB3U},
    {0, 0x43E8E9FBU, 0x4AFD832FU, 0x43105674U, 0x9D993DAEU, 0x46C1D919U, 0xD8ED28BEU},
    {1, 0x43E8E9FBU, 0x4AFD832FU, 0x43105674U, 0x9D993DAEU, 0x43F2F4C9U, 0xDEB0AAE5U},
    {2, 0x42E9EDB6U, 0xE53026D1U, 0x4405EF67U, 0x6C279265U, 0x3F20F052U, 0x5BDDBCFCU},
    {0, 0x42E9EDB6U, 0xE53026D1U, 0x4405EF67U, 0x6C279265U, 0x46B3C088U, 0x13ACC64FU},
    {1, 0x42E9EDB6U, 0xE53026D1U, 0x4405EF67U, 0x6C279265U, 0x44093ED5U, 0x2351139CU},
    {2, 0x43DE3B7CU, 0x31B93A2DU, 0x43916CF9U, 0xC8CF00E8U, 0x408A10E2U, 0x7941B443U},
    {0, 0x43DE3B7CU, 0x31B93A2DU, 0x43916CF9U, 0xC8CF00E8U, 0x4737E3BDU, 0x579C357EU},
    {1, 0x43DE3B7CU, 0x31B93A2DU, 0x43916CF9U, 0xC8CF00E8U, 0x440378FCU, 0x8B105D50U},
    {2, 0x43BEB44FU, 0xED844BE6U, 0x43C51DC4U, 0x0B2EFCD1U, 0x4035533DU, 0xFA6FD3C6U},
    {0, 0x43BEB44FU, 0xED844BE6U, 0x43C51DC4U, 0x0B2EFCD1U, 0x47446AA9U, 0xFF518683U},
    {1, 0x43BEB44FU, 0xED844BE6U, 0x43C51DC4U, 0x0B2EFCD1U, 0x44023BF6U, 0x00F89162U},
    {2, 0x43CE60DBU, 0xFE14AC3FU, 0x43BC71ABU, 0x6A3B46D5U, 0x40509E36U, 0x0C7CFEE2U},
    {0, 0x43CE60DBU, 0xFE14AC3FU, 0x43BC71ABU, 0x6A3B46D5U, 0x474C336FU, 0x96CCBCC0U},
    {1, 0x43CE60DBU, 0xFE14AC3FU, 0x43BC71ABU, 0x6A3B46D5U, 0x44064CD8U, 0xD99927D5U},
    {0, 0x488A8CD5U, 0xFA609133U, 0x41100000U, 0x00000000U, 0x495D300BU, 0x78F8B580U},
    {0, 0x4ABE6E0AU, 0x02D410CAU, 0x41100000U, 0x00000000U, 0x4B8F04C6U, 0x41C48A7EU},
    {0, 0x4940EC58U, 0x02EF5266U, 0x41100000U, 0x00000000U, 0x4A11276EU, 0x03AB2700U},
    {0, 0x4915AFE7U, 0xD0ED1B40U, 0x41100000U, 0x00000000U, 0x49EB1BE1U, 0xC5286210U},
    {0, 0x493AA858U, 0xEB08BA37U, 0x41100000U, 0x00000000U, 0x4A0CA937U, 0x92E57462U},
    {0, 0x48C9D97DU, 0xDEE30CFAU, 0x41100000U, 0x00000000U, 0x499C4FDDU, 0x569BD038U},
    {0, 0x48D5A52BU, 0x55FFE148U, 0x41100000U, 0x00000000U, 0x49AB0E76U, 0x2B7FD99AU},
    {0, 0x4853269AU, 0x3F1A631BU, 0x41100000U, 0x00000000U, 0x4927F040U, 0xCEE0FBE2U},
    {0, 0x48D6A37FU, 0xDEDAA3BBU, 0x41100000U, 0x00000000U, 0x49AC4C5FU, 0xD6914CAAU},
    {0, 0x4961F1F1U, 0xAA78309BU, 0x41100000U, 0x00000000U, 0x4A3A6E6EU, 0x15163CC2U},
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static void literal_cut_words(void)
{
    size_t i;

    for (i = 0; i < COUNT(literal_f); i++)
    {
        nd_double d;

        CHECK(nd_double_from_text(&d, literal_f[i].text[0] == '-' ? literal_f[i].text + 1
                                                                   : literal_f[i].text));
        if (literal_f[i].text[0] == '-')
        {
            if (nd_float_cut(&d) != 0)
            {
                CHECK(nd_float_neg(nd_float_cut(&d)) == literal_f[i].hi);
            }
            else
            {
                CHECK(literal_f[i].hi == 0);
            }
        }
        else if (nd_float_cut(&d) != literal_f[i].hi)
        {
            printf("    literal %s: got %08" PRIX32 ", real %08" PRIX32 "\n", literal_f[i].text,
                   nd_float_cut(&d), literal_f[i].hi);
            ptest_failed_checks++;
        }
    }
}

static void literal_double_words(void)
{
    size_t i;

    for (i = 0; i < COUNT(literal_d); i++)
    {
        nd_double d;
        uint32_t hi;
        uint32_t lo;
        int neg = literal_d[i].text[0] == '-';

        CHECK(nd_double_from_text(&d, neg ? literal_d[i].text + 1 : literal_d[i].text));
        if (neg && d.exp != 0)
        {
            d.neg = 1;
        }
        nd_double_words(&d, &hi, &lo);
        if (hi != literal_d[i].hi || lo != literal_d[i].lo)
        {
            printf("    REAL8 literal %s: got %08" PRIX32 " %08" PRIX32 ", real %08" PRIX32
                   " %08" PRIX32 "\n",
                   literal_d[i].text, hi, lo, literal_d[i].hi, literal_d[i].lo);
            ptest_failed_checks++;
        }
    }
}

static void start_value_rounds(void)
{
    size_t i;

    for (i = 0; i < COUNT(start_f); i++)
    {
        nd_double d;
        uint32_t w;
        int neg = start_f[i].text[0] == '-';

        CHECK(nd_double_from_text(&d, neg ? start_f[i].text + 1 : start_f[i].text));
        w = nd_float_round(&d);
        if (neg)
        {
            w = nd_float_neg(w);
        }
        if (w != start_f[i].hi)
        {
            printf("    start value %s: got %08" PRIX32 ", real %08" PRIX32 "\n",
                   start_f[i].text, w, start_f[i].hi);
            ptest_failed_checks++;
        }
    }
    for (i = 0; i < COUNT(start_d); i++)
    {
        nd_double d;
        uint32_t hi;
        uint32_t lo;
        int neg = start_d[i].text[0] == '-';

        CHECK(nd_double_from_text(&d, neg ? start_d[i].text + 1 : start_d[i].text));
        if (neg && d.exp != 0)
        {
            d.neg = 1;
        }
        nd_double_words(&d, &hi, &lo);
        if (hi != start_d[i].hi || lo != start_d[i].lo)
        {
            printf("    REAL8 start value %s: got %08" PRIX32 " %08" PRIX32 ", real %08" PRIX32
                   " %08" PRIX32 "\n",
                   start_d[i].text, hi, lo, start_d[i].hi, start_d[i].lo);
            ptest_failed_checks++;
        }
    }
}

static void from_words(nd_double *d, uint32_t hi, uint32_t lo)
{
    d->neg = (uint8_t)(hi >> 31);
    d->exp = (uint16_t)((hi >> 22) & 0x1FFu);
    d->frac = ((uint64_t)(hi & 0x3FFFFFu) << 32) | lo;
}

static void arithmetic_matches_nd500x(void)
{
    size_t i;

    for (i = 0; i < COUNT(arith); i++)
    {
        nd_double a;
        nd_double b;
        nd_double r;
        uint32_t hi;
        uint32_t lo;

        from_words(&a, arith[i].ahi, arith[i].alo);
        from_words(&b, arith[i].bhi, arith[i].blo);
        if (arith[i].op == 0)
        {
            nd_mul(&r, &a, &b);
        }
        else if (arith[i].op == 1)
        {
            nd_add(&r, &a, &b);
        }
        else
        {
            nd_div(&r, &a, &b);
        }
        nd_double_words(&r, &hi, &lo);
        if (hi != arith[i].rhi || lo != arith[i].rlo)
        {
            printf("    row %zu (op %d): got %08" PRIX32 " %08" PRIX32 ", want %08" PRIX32
                   " %08" PRIX32 "\n",
                   i, arith[i].op, hi, lo, arith[i].rhi, arith[i].rlo);
            ptest_failed_checks++;
        }
    }
}

/* Manual 6.5.1: a result too large is the largest value. Measured on the real compiler:
 * 5.9E76 and 9.0E76 are 0x7FFFFFFF as a literal; as a start value 5.8E76 is 0x80000000. */
static void range_ends(void)
{
    nd_double d;
    int32_t v;

    CHECK(nd_double_from_text(&d, "9.0E76"));
    CHECK(nd_float_cut(&d) == 0x7FFFFFFFu);
    CHECK(nd_float_round(&d) == 0x80000000u); /* 1 added to the largest word (RL25) */
    CHECK(nd_double_from_text(&d, "1.0E-76"));
    CHECK(nd_float_cut(&d) == 0x01500000u);
    CHECK(nd_float_whole(0x40400000u, &v) && v == 1);
    CHECK(nd_float_whole(0xC0400000u, &v) && v == -1);
    CHECK(nd_float_whole(0x43FFFF00u, &v) && v == 32767);
    CHECK(!nd_float_whole(0x43FFFF80u, &v));   /* 32767.5 */
    CHECK(!nd_float_whole(0x40600000u, &v));   /* 1.5 */
    CHECK(!nd_float_whole(0x44000000u, &v));   /* 32768.0 */
}

/* The whole-number test on the double (REAL8): the integer operand or the 8-byte constant.
 * Every row is a literal of tests/oracle/real/RL19 and the operand the real compiler wrote
 * for it (D STZ / D MOVE 3F, 40, FF as an integer; 32768.0 and 100000.0 as the constant CC). */
static void double_whole_numbers(void)
{
    static const struct
    {
        const char *text;
        int whole;
        int32_t value;
    } rows[] = {{"0.0", 1, 0},      {"1.0", 1, 1},          {"63.0", 1, 63},
                {"64.0", 1, 64},    {"255.0", 1, 255},      {"32768.0", 0, 0},
                {"100000.0", 0, 0}, {"0.5", 0, 0},          {"0.1", 0, 0},
                {"3.14159", 0, 0},  {"100.0", 1, 100},      {"2147483648.0", 0, 0}};
    nd_double d;
    int32_t v = -1;
    size_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        CHECK(nd_double_from_text(&d, rows[i].text));
        CHECK(nd_double_whole(&d, &v) == rows[i].whole);
        if (rows[i].whole)
        {
            CHECK(v == rows[i].value);
        }
    }
    CHECK(nd_double_from_text(&d, "100.0"));
    nd_double_neg(&d); /* -100.0 (RL19: the minus of a literal flips the sign) */
    CHECK(nd_double_whole(&d, &v) && v == -100);
    CHECK(nd_double_from_text(&d, "0.0"));
    nd_double_neg(&d); /* a zero stays zero */
    CHECK(nd_double_whole(&d, &v) && v == 0);
}

/* The whole-number test is on the 32-bit word (RL34: 1.0000000001 is the integer 1, 2.9999999999
 * is not whole) and the signed arithmetic of the fold gives the real compiler's words (RL30 to
 * RL33: 3.3 / 1.1 is the integer 3, 1.0 / 0.0 and 1.0E60 * 1.0E60 the largest value, a negative
 * underflow the word 0x80000000). */
static void fold_rules(void)
{
    static const struct
    {
        const char *text;
        int whole;
        int32_t value;
    } rows[] = {{"1.0000000001", 1, 1},     {"3.00000001", 1, 3},   {"2.9999999999", 0, 0},
                {"32767.0000001", 1, 32767}, {"0.9999999999", 0, 0}, {"100.000000000001", 1, 100}};
    nd_double a;
    nd_double b;
    nd_double r;
    int32_t v = 0;
    size_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        CHECK(nd_double_from_text(&a, rows[i].text));
        CHECK(nd_double_whole(&a, &v) == rows[i].whole);
        if (rows[i].whole)
        {
            CHECK(v == rows[i].value);
        }
    }
    CHECK(nd_double_from_text(&a, "3.3"));
    CHECK(nd_double_from_text(&b, "1.1"));
    nd_div_signed(&r, &a, &b);
    CHECK(nd_double_whole(&r, &v) && v == 3);
    CHECK(nd_double_from_text(&a, "0.1"));
    CHECK(nd_double_from_text(&b, "0.2"));
    nd_add_signed(&r, &a, &b);
    CHECK(nd_float_cut(&r) == UINT32_C(0x3FCCCCCC)); /* RL31: F MOVE 0x3FCCCCCC */
    nd_sub_signed(&r, &a, &a);
    CHECK(nd_float_cut(&r) == 0u);
    CHECK(nd_double_from_text(&a, "1.0"));
    CHECK(nd_double_from_text(&b, "0.0"));
    nd_div_signed(&r, &a, &b);
    CHECK(nd_float_cut(&r) == UINT32_C(0x7FFFFFFF)); /* RL32 */
    nd_double_neg(&a);
    nd_div_signed(&r, &a, &b);
    CHECK(nd_float_cut(&r) == UINT32_C(0xFFFFFFFF));
    CHECK(nd_double_from_text(&a, "1.0E-60"));
    nd_mul_signed(&r, &a, &a);
    CHECK(nd_float_cut(&r) == 0u);
    nd_double_neg(&a);
    nd_mul_signed(&r, &a, &b); /* a zero operand: positive zero */
    CHECK(nd_float_cut(&r) == 0u);
    CHECK(nd_double_from_text(&b, "1.0E-60"));
    nd_mul_signed(&r, &a, &b);
    CHECK(nd_float_cut(&r) == UINT32_C(0x80000000));
}

const ptest_case realnum_cases[] = {
    {"realnum: the fold of literals and the whole-number test on the word", fold_rules},
    {"realnum: literal cut to 32 bits equals the real compiler's word", literal_cut_words},
    {"realnum: REAL8 literal equals the real compiler's double", literal_double_words},
    {"realnum: start values equal the real compiler's rounded words", start_value_rounds},
    {"realnum: D MUL2, ADD2, DIV2 equal nd500x", arithmetic_matches_nd500x},
    {"realnum: ends of the range and the whole-number test", range_ends},
    {"realnum: the whole-number test on a double (REAL8 operand forms)", double_whole_numbers},
    {NULL, NULL}};
