/*
 * iodevs.c - ND-100 I/O device register lookup table
 *
 * GENERATED FILE - do not edit by hand.
 * Regenerate with:  python3 gen_iodevs.py > iodevs.c
 * Source of truth:  io-devices.json
 *
 * Design: each device type declares its register map ONCE (an array
 * indexed by IOX offset).  The base table has one row per thumbwheel
 * base address and points at a device type.  iox_lookup() resolves
 * base+offset at run time, and lists ALL device types that claim an
 * address (mutually-exclusive hardware conflicts) instead of silently
 * picking one.
 *
 * All addresses in comments are OCTAL (matching IOX encoding).
 */

#include "iodevs.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* rtc - Real-Time Clock (register_count=4) */
static const struct iox_reg regs_rtc[4] = {
	{ "Read Data Register", "Read", "b0-15=Returns 0" }, /* off 0 */
	{ "Clear Counter", "Write", "" }, /* off 1 */
	{ "Read Status Register", "Read", "b0=Interrupt Enabled - clock will interrupt on next pulse; b1=(unused); b2=External Hold Pulse received; b3=Ready for Transfer - clock pulse occurred; b4-15=(unused)" }, /* off 2 */
	{ "Write Control Register", "Write", "b0=Enable interrupt on Ready for Transfer; b1=Return address on opcom segment (RETSG); b2-9=(unused); b10-11=Frequency select (0=Stop, 1=100us, 2=10us, 3=1us); b12=External Hold Enable (1=enable, 0=disable); b13=Clear Ready for Transfer flag; b14=Clear External Hold signal; b15=Restart clock (preset to N-1)" }, /* off 3 */
};

/* terminal - Terminal / Async Serial Line (register_count=8) */
static const struct iox_reg regs_terminal[8] = {
	{ "Read Input Data", "Read", "" }, /* off 0 */
	{ "Write (No Operation)", "Write", "" }, /* off 1 */
	{ "Read Input Status", "Read", "b0=Interrupt Enabled - data available gives interrupt; b1=(unused); b2=Device Activated; b3=Ready for Transfer - data available; b4=Error OR - inclusive OR of bits 5-7; b5=Framing Error; b6=Parity Error; b7=Overrun; b8-10=(unused); b11=Carrier Missing; b12-15=(unused)" }, /* off 2 */
	{ "Write Input Control", "Write", "b0=Enable interrupt on data available; b1=(unused); b2=Activate Device; b3=Test Mode; b4=Device Clear; b5-10=(unused); b11-12=Character Length (0=8, 1=7, 2=6, 3=5); b13=Stop Bits (0=2 bits, 1=1 bit); b14=Parity (0=none, 1=even parity); b15=(unused)" }, /* off 3 */
	{ "Read (Returns 0)", "Read", "" }, /* off 4 */
	{ "Write Output Data", "Write", "" }, /* off 5 */
	{ "Read Output Status", "Read", "b0=Interrupt Enabled - ready gives interrupt; b1-2=(unused); b3=Ready for Transfer; b4-15=(unused)" }, /* off 6 */
	{ "Write Output Control", "Write", "b0=Enable interrupt on ready for transfer; b1-15=(unused)" }, /* off 7 */
};

/* paper_tape - Paper Tape Reader (register_count=4) */
static const struct iox_reg regs_paper_tape[4] = {
	{ "Read Data", "Read", "" }, /* off 0 */
	{ "Write Data Buffer", "Write", "" }, /* off 1 */
	{ "Read Status", "Read", "b0=Interrupt Enabled; b1=(unused); b2=Read Active; b3=Ready for Transfer; b4-15=(unused)" }, /* off 2 */
	{ "Write Control", "Write", "b0=Interrupt Enable; b1=(unused); b2=Activate; b3=Ready for Transfer; b4=Device Clear; b5-15=(unused)" }, /* off 3 */
};

/* paper_tape_writer - Paper Tape Punch (Writer) (register_count=4) */
static const struct iox_reg regs_paper_tape_writer[4] = {
	{ "Read Data Register (test mode)", "Read", "" }, /* off 0 */
	{ "Write Data Buffer", "Write", "" }, /* off 1 */
	{ "Read Status", "Read", "b0=Interrupt Enabled; b1=(unused); b2=Device Active; b3=Ready for Transfer; b4-15=(unused)" }, /* off 2 */
	{ "Write Control Word", "Write", "b0=Enable interrupt; b1=(unused); b2=Activate device (punch buffered character); b3=Test mode (read back buffer); b4=Device Clear; b5-15=(unused)" }, /* off 3 */
};

/* line_printer - Line Printer (register_count=4) */
static const struct iox_reg regs_line_printer[4] = {
	{ "Read Data", "Read", "" }, /* off 0 */
	{ "Write Data", "Write", "" }, /* off 1 */
	{ "Read Status", "Read", "b0=Interrupt enabled on ready; b1=Interrupt enabled on error; b2=(unused); b3=Ready for Transfer; b4=Error (bit 5 or 6 set); b5=Line printer not ready; b6=Out of paper; b7=Compressed pitch; b8=LP9 (format/control code mode); b9=Inhibit (illegal character in buffer); b10=(unused); b11-12=Band detect (00=128ch, 01=96ch, 10=64ch, 11=48ch); b13-15=(unused)" }, /* off 2 */
	{ "Write Control", "Write", "b0=Enable interrupt on ready for transfer; b1=Enable interrupt on error; b2=Activate (print character in buffer); b3=Test mode; b4=Device and interface clear; b5-15=(unused)" }, /* off 3 */
};

/* smd - SMD / ECC Disk Controller (ND632) (register_count=8) */
static const struct iox_reg regs_smd[8] = {
	{ "Read Core Address", "Read", "" }, /* off 0 */
	{ "Load Core Address", "Write", "" }, /* off 1 */
	{ "Read Seek Condition (CWR=0) / Read ECC Count (CWR=1)", "Read", "b0-7=Seek Complete status for units 0-7; b8-10=Unit number from last control word; b11=Seek Error for selected unit; b12=SMD 15MHz (always 1 for ND632); b13=ECC error is correctable; b14=ECC parity error (HW fault); b15=Last field read was address field" }, /* off 2 */
	{ "Load Block Address I (CWR=0) / Load Block Address II (CWR=1)", "Write", "" }, /* off 3 */
	{ "Read Status (CWR=0) / Read ECC Pattern (CWR=1)", "Read", "b0=Interrupt Enabled; b1=Error Interrupt Enabled; b2=Active (controller busy); b3=Ready for Transfer; b4=Hardware Error (inclusive OR); b5=Illegal Load; b6=Timeout; b7=Hardware Error 2 (disk fault); b8=Address Mismatch; b9=(reserved); b10=Comparer Error; b11-12=(reserved); b13=Disk Unit Not Ready; b14=On Cylinder; b15=CWR bit (register multiplex)" }, /* off 4 */
	{ "Load Control Word", "Write", "b0=Enable interrupt on Not Active; b1=Enable interrupt on Errors; b2=Active (start operation, triggers seek); b3=Test Mode; b4=Device Clear; b5-6=Core address bits 16-17; b7-9=Unit Select (max 4 units); b10=Marginal Recovery Cycle; b11-14=Operation Code: 0=Read 1=Write 2=ReadParity 3=Compare 4=Seek 5=Format 6=SeekComplete 7=ReturnToZero 8=RunECC 9=SelectRelease; b15=CWR bit (register multiplex)" }, /* off 5 */
	{ "Read Block Address I (CWR=0) / Read Block Address II (CWR=1)", "Read", "" }, /* off 6 */
	{ "Load Word Count (CWR=0) / Load ECC Control (CWR=1)", "Write", "" }, /* off 7 */
};

/* winchester - Winchester (ST506) Disk Controller ND-3041 / ND-3038 (register_count=8) */
static const struct iox_reg regs_winchester[8] = {
	{ "Read Memory Address", "Read", "" }, /* off 0 */
	{ "Load Memory Address", "Write", "" }, /* off 1 */
	{ "Read Sector Counter", "Read", "" }, /* off 2 */
	{ "Load Block Address", "Write", "b0-4=Sector; b5-15=Cylinder" }, /* off 3 */
	{ "Read Status Register", "Read", "b0=Ready for transfer / interrupt enabled; b1=Error interrupt enabled; b2=Device active; b3=Device ready for transfer; b4=Inclusive OR of errors (bits 5-11); b5=Write protect violation; b6=Timeout; b7=Missing clock / disk fault / seek error; b8=Address mismatch; b9=Parity error; b10=Compare error; b11=DMA error; b12=(unused); b13=3041: always 1; 3038: read/write gate active (distinguishes 3038 from 3041); b14=On cylinder; b15=Always 0 (distinguishes from 10MB Hawk controller)" }, /* off 4 */
	{ "Load Control Word", "Write", "b0=Enable interrupt on device ready; b1=Enable interrupt on errors; b2=Activate device; b3=Test mode; b4=Device clear; b5-8=Head number; b9=Unit number (max 2 units); b10=(unused); b11-13=Operation: 0=ReadTransfer 1=WriteTransfer 2=ReadParity 3=Compare 4=Seek 5=WriteFormat 6=LoadAddlControl(3038) 7=ReturnToZeroSeek; b14=Seek direction (0=toward cylinder 0), active during Seek only; b15=Bad track (read reallocated track)" }, /* off 5 */
	{ "Read Block Address (maintenance)", "Read", "" }, /* off 6 */
	{ "Load Word Counter Register", "Write", "" }, /* off 7 */
};

/* hawk - Hawk 10MB Disk Controller (register_count=8) */
static const struct iox_reg regs_hawk[8] = {
	{ "Read Core Address", "Read", "" }, /* off 0 */
	{ "Load Core Address", "Write", "" }, /* off 1 */
	{ "Read Sector Counter", "Read", "" }, /* off 2 */
	{ "Load Block Address", "Write", "b0-4=Sector; b5=Surface (0=upper, 1=lower); b6-14=Cylinder; b15=Disk (1=fixed, 0=removable)" }, /* off 3 */
	{ "Read Status Register", "Read", "b0=Ready for transfer / interrupt enabled; b1=Error interrupt enabled; b2=Device active; b3=Device ready for transfer; b4=Inclusive OR of errors (bits 5-11); b5=Write protect violation; b6=Timeout; b7=Hardware error; b8=Address mismatch; b9=Parity error; b10=Compare error; b11=Missing clock(s); b12=Transfer complete (word count reached 0); b13=Transfer on (read/write gate active); b14=On cylinder; b15=Loaded by previous control word / Write format" }, /* off 4 */
	{ "Load Control Word", "Write", "b0=Enable interrupt on device ready; b1=Enable interrupt on errors; b2=Activate device; b3=Test mode; b4=Device clear; b5=Address bit 16; b6=Address bit 17; b7-8=(not assigned); b9-10=Unit select (00=Unit0 .. 11=Unit3) per doc; b11-12=Operation: 00=ReadTransfer 01=WriteTransfer 10=ReadParity 11=Compare; b13=(not assigned); b14=Marginal recovery; b15=Write format" }, /* off 5 */
	{ "Read Block Address (Seek instruction)", "Read", "" }, /* off 6 */
	{ "Load Word Counter Register", "Write", "" }, /* off 7 */
};

/* scsi - SCSI Disk Controller (NCR 5386) ND-3201/3204/3205/3206/3207 (register_count=62) */
static const struct iox_reg regs_scsi[62] = {
	{ "Read Memory Address bits 0-15", "Read", "" }, /* off 0 */
	{ "Write Memory Address bits 0-15", "Write", "" }, /* off 1 */
	{ "Read Data (IOX mode, 16-bit)", "Read", "" }, /* off 2 */
	{ "Write Data (IOX mode, 16-bit)", "Write", "" }, /* off 3 */
	{ "Read Status", "Read", "b0=Interrupt enabled (from control word bit 0); b1=(unused); b2=Busy / Active; b3=Ready for transfer; b4=OR of errors (only BERROR bit 11) - never set in emulator; b5=Reset on SCSI bus (interrupts if bit 0 set); b6=NCR 5386 disabled; b7=Single-ended SCSI driver selected; b8=Data request from NCR 5386; b9=Interrupt from NCR 5386 (interrupts if bit 0 set); b10=Data acknowledge to NCR 5386; b11=BERROR (ND-100 bus DMA error) - never set in emulator; b12=BSY from SCSI bus; b13=REQ from SCSI bus; b14=ACK from SCSI bus; b15=Differential SCSI receivers selected" }, /* off 4 */
	{ "Write Control", "Write", "b0=Enable interrupt; b1=(unused); b2=Activate; b3=Test; b4=Clear device; b5=ND-100 DMA enable; b6=Write ND-100 memory; b7-9=(not used; 8,9 must be zero); b10=Reset SCSI to bus; b11-15=(not used)" }, /* off 5 */
	{ "Read Memory Address bits 16-23", "Read", "" }, /* off 6 */
	{ "Write Memory Address bits 16-23", "Write", "" }, /* off 7 */
	{ "Read External Wordcount bits 16-23 (ND-3204)", "Read", "" }, /* off 8 */
	{ "(Not Used)", "None", "" }, /* off 9 */
	{ "Read External Wordcount bits 0-15 (ND-3204)", "Read", "" }, /* off 10 */
	{ NULL, NULL, NULL }, /* off 11: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 12: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 13: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 14: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 15: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 16: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 17: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 18: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 19: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 20: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 21: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 22: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 23: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 24: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 25: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 26: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 27: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 28: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 29: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 30: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 31: undefined/reserved */
	{ "NCR 5386 Data Register (read)", "Read", "" }, /* off 32 */
	{ "NCR 5386 Data Register (write)", "Write", "" }, /* off 33 */
	{ "NCR Command Register (read)", "Read", "" }, /* off 34 */
	{ "NCR Command Register (write)", "Write", "" }, /* off 35 */
	{ "NCR Control Register (read)", "Read", "b0=Select enable; b1=Reselect enable; b2=Parity enable; b3-7=(unused)" }, /* off 36 */
	{ "NCR Control Register (write)", "Write", "" }, /* off 37 */
	{ "Destination ID Register (read)", "Read", "" }, /* off 38 */
	{ "Destination ID Register (write)", "Write", "" }, /* off 39 */
	{ "Auxiliary Status (read)", "Read", "" }, /* off 40 */
	{ "Auxiliary Status (write)", "Write", "" }, /* off 41 */
	{ "Own ID Number (read)", "Read", "" }, /* off 42 */
	{ "Own ID Number (write)", "Write", "" }, /* off 43 */
	{ "Interrupt Register (read)", "Read", "" }, /* off 44 */
	{ "(Not Used)", "None", "" }, /* off 45 */
	{ "Source ID (read)", "Read", "" }, /* off 46 */
	{ NULL, NULL, NULL }, /* off 47: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 48: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 49: undefined/reserved */
	{ "Diagnostic Status (read)", "Read", "" }, /* off 50 */
	{ NULL, NULL, NULL }, /* off 51: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 52: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 53: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 54: undefined/reserved */
	{ NULL, NULL, NULL }, /* off 55: undefined/reserved */
	{ "Transfer Counter MSB (read)", "Read", "" }, /* off 56 */
	{ "Transfer Counter MSB (write)", "Write", "" }, /* off 57 */
	{ "Transfer Counter 2nd byte (read)", "Read", "" }, /* off 58 */
	{ "Transfer Counter 2nd byte (write)", "Write", "" }, /* off 59 */
	{ "Transfer Counter LSB (read)", "Read", "" }, /* off 60 */
	{ "Transfer Counter LSB (write)", "Write", "" }, /* off 61 */
};

/* floppy_dma - Floppy DMA Controller (register_count=8) */
static const struct iox_reg regs_floppy_dma[8] = {
	{ "Read Data Register", "Read", "" }, /* off 0 */
	{ "(Not Used)", "None", "" }, /* off 1 */
	{ "Read Status Register 1", "Read", "b0=(unused); b1=Interrupt Enabled; b2=Device Active (controller busy); b3=Ready for Transfer; b4=Error OR (inclusive OR of errors); b5=Deleted Record / EOF marker; b6=Internal retry (no error); b7=Hard Error (no memory contact); b8-14=Error code from controller; b15=Dual Density controller" }, /* off 2 */
	{ "Load Control Word", "Write", "b0=(unused); b1=Enable Interrupt; b2=Activate Autoload; b3=Test Mode; b4=Device Clear; b5=Enable Streamer; b6-7=(unused); b8=Execute Command (from command block in memory); b9-13=Test Data (when test mode active); b14-15=(unused)" }, /* off 3 */
	{ "Read Status Register 2", "Read", "b0-1=Bytes per Sector encoding; b2=Double Sided diskette; b3=Double Density format; b4-15=(unused)" }, /* off 4 */
	{ "Load Pointer High", "Write", "" }, /* off 5 */
	{ "(Not Used)", "None", "" }, /* off 6 */
	{ "Load Pointer Low / Load Data", "Write", "" }, /* off 7 */
};

/* floppy_pio - Floppy PIO Controller (register_count=8) */
static const struct iox_reg regs_floppy_pio[8] = {
	{ "Read Data Buffer (RDAT)", "Read", "" }, /* off 0 */
	{ "Write Data Buffer", "Write", "" }, /* off 1 */
	{ "Read Status Register 1 (RSR1)", "Read", "b0=(not used); b1=Interrupt enabled; b2=Device busy; b3=Device ready for transfer; b4=Inclusive OR of status register 2 (error occurred); b5=Deleted data address mark (deleted record); b6=Read or write operation completed; b7=Seek or recalibrate completed; b8=Timeout (~1.5s); b9-11=UNCERTAIN (doc: formatting; emulator derives from buffer-address bits)" }, /* off 2 */
	{ "Write Control Word (WCWD)", "Write", "b0=(not used); b1=Enable interrupt; b2=Autoload; b3=Test mode; b4=Device clear (deselects drive); b5=Clear interface buffer address; b6=Enable timeout; b7=(not used); b8=Format track command; b9=Write data command; b10=Write deleted data command; b11=Read ID command; b12=Read data command; b13=Seek command; b14=Recalibrate command; b15=Control reset" }, /* off 3 */
	{ "Read Status Register 2 (RSR2)", "Read", "b0-7=(not used); b8=Drive not ready (unpowered, door open, no diskette, invalid address); b9=Write protected diskette; b10=(not used); b11=Sector missing; b12=CRC error; b13=(not used); b14=Data overrun" }, /* off 4 */
	{ "Write Drive Address / Difference (WDAD)", "Write", "" }, /* off 5 */
	{ "Read Test Data (RTST)", "Read", "" }, /* off 6 */
	{ "Write Sector (WSCT)", "Write", "" }, /* off 7 */
};

/* magtape - Magnetic Tape Controller (ND-3020) (register_count=8) */
static const struct iox_reg regs_magtape[8] = {
	{ "Read Data Register (8-bit)", "Read", "" }, /* off 0 */
	{ "Write Data Buffer", "Write", "" }, /* off 1 */
	{ "Read Status Register", "Read", "b0=Interrupt enabled; b3=Ready for transfer" }, /* off 2 */
	{ "Write Control Word", "Write", "b2=Activate" }, /* off 3 */
	{ "(Undefined)", "None", "" }, /* off 4 */
	{ "(Undefined)", "None", "" }, /* off 5 */
	{ "(Undefined)", "None", "" }, /* off 6 */
	{ "(Undefined)", "None", "" }, /* off 7 */
};

/* ethernet - Ethernet II Controller (PCB 3094) (register_count=4) */
static const struct iox_reg regs_ethernet[4] = {
	{ "Read Data Register", "Read", "" }, /* off 0 */
	{ "Write Data Buffer", "Write", "" }, /* off 1 */
	{ "Read Status Register", "Read", "b0=Interrupt enabled onto ND-100 bus; b2=Interrupt set for ND-100 on level 12; b4=Reset active; b5=Halt; b6=Memory is 512 Kbytes (always 0); b8-15=Bank number (memoryBank, =16)" }, /* off 2 */
	{ "Write Control Word", "Write", "b0=Enable SCIP interrupt; b1=(not used); b2=ND Interrupt (set interrupt on MFP from ND); b3=Start OPCOM; b4=Reset; b5=Halt; b6=Power low; b7=(not used); b8=Disable check bit; b9-15=(not used)" }, /* off 3 */
};

/* hdlc - HDLC / MegaLink Controller (PCB 3015 / 3023) (register_count=16) */
static const struct iox_reg regs_hdlc[16] = {
	{ "Receiver Data Register (RxDR)", "Read", "" }, /* off 0 */
	{ "Parameter Control Register", "Write", "b0=CRC-X; b1=CRC-Y; b2=CRC-Z; b3=Idle mode; b4=Select A mode; b5=Strip GO; b6=Protocol select 1; b7=All parties address" }, /* off 1 */
	{ "Receiver Status Register (RDSRH)", "Read", "" }, /* off 2 */
	{ "Sync/Address Register", "Write", "" }, /* off 3 */
	{ "Character Length", "Read", "" }, /* off 4 */
	{ "Transmitter Data Register", "Write", "" }, /* off 5 */
	{ "Transmitter Status Register (TDSRH)", "Read", "" }, /* off 6 */
	{ "Transmitter Control Register", "Write", "" }, /* off 7 */
	{ "Read Receiver Transfer Status (RRTS)", "Read", "b0=Data available; b1=Status available; b2=Receiver active; b3=Sync flag received; b4=DMA module request; b5=Signal detector (SD); b6=Data set ready (DSR); b7=Ring indicator (RI); b8=Block end; b9=Frame end; b10=List end; b11=List empty; b12=(undefined); b13=X21D; b14=X21S; b15=Receiver overrun" }, /* off 8 */
	{ "Write Receiver Transfer Control", "Write", "b0=Data available IE; b1=Status available IE; b2=Enable receiver; b3=Enable receiver DMA; b4=DMA module IE; b5=Device clear / select maintenance; b6=DTR; b7=Modem status change IE; b8=Block end IE; b9=Frame end IE; b10=List end IE; b15=Bit 15" }, /* off 9 */
	{ "Read Transmitter Transfer Status (RTTS)", "Read", "b0=Transmit buffer empty; b1=Transmitter underrun; b2=Transmitter active; b4=DMA module request; b6=Ready for sending (CTS/RFS); b8=Block end; b9=Frame end; b10=List end; b11=Transmission finished; b15=Illegal" }, /* off 10 */
	{ "Write Transmitter Transfer Control", "Write", "b0=Transmit buffer empty IE; b1=Transmitter underrun IE; b2=Transmitter enabled; b3=Enable transmitter DMA; b4=DMA module IE; b5=Half duplex; b6=Request to send; b7=Modem status change IE; b8=Block end IE; b9=Frame end IE; b10=List end IE; b15=Bit 15" }, /* off 11 */
	{ "Read DMA Address", "Read", "" }, /* off 12 */
	{ "Write DMA Address", "Write", "" }, /* off 13 */
	{ "Read DMA Command Register", "Read", "" }, /* off 14 */
	{ "Write DMA Command", "Write", "" }, /* off 15 */
};

/* nd500_interface - ND-500 Interface (register_count=16) */
static const struct iox_reg regs_nd500_interface[16] = {
	{ "Read MAR x2", "Read", "" }, /* off 0 */
	{ "Load MAR x2", "Write", "" }, /* off 1 */
	{ "Read Status", "Read", "b0=Interrupt enabled; b1=(unused); b2=ND-500 busy; b3=ND-500 finished; b4=Error; b5=Interface locked (ND-500 running); b6=DMA error; b7=ND-500 power fault; b8=ND-500 power off; b9=ND-500 micro clock stopped; b10-14=ND-500 stop reason; b15=CONTROL register bit 15" }, /* off 2 */
	{ "Load Status (test mode only)", "Write", "" }, /* off 3 */
	{ "Read Control", "Read", "" }, /* off 4 */
	{ "Load Control", "Write", "b0=Enable interrupt from ND-500; b1=(unused); b2=Activate ND-500 operation (locks communication); b3=Test mode; b4=ND-500 programmed clear; b5=Disable TAG-IN decoding when locked; b6=DMA error; b7=Command chaining; b8-14=ND-500 operation code; b15=(unused)" }, /* off 5 */
	{ "Master Clear / Read Data (test)", "Write/Read", "" }, /* off 6 */
	{ "Terminate / Load Data (test)", "Write", "" }, /* off 7 */
	{ "Read TAG-IN / Read Upper Limit (test)", "Read", "" }, /* off 8 */
	{ "Write TAG-OUT / Load Upper Limit (test)", "Write", "" }, /* off 9 */
	{ "Read Lower Limit (test only)", "Read", "" }, /* off 10 */
	{ "Write DATAX / Load Lower Limit (test)", "Write", "" }, /* off 11 */
	{ "Read Locked (test only)", "Read", "" }, /* off 12 */
	{ "Write Data", "Write", "" }, /* off 13 */
	{ "Read Locked", "Read", "" }, /* off 14 */
	{ "Return Gate (RETG5)", "Write", "b1=Stop microclock (halts ND-500 CPU)" }, /* off 15 */
};

/* nord50 - NORD-50/1 Registers (register_count=4) */
static const struct iox_reg regs_nord50[4] = {
	{ "(Undefined)", "Read/Write", "" }, /* off 0 */
	{ "(Undefined)", "Read/Write", "" }, /* off 1 */
	{ "(Undefined)", "Read/Write", "" }, /* off 2 */
	{ "(Undefined)", "Read/Write", "" }, /* off 3 */
};

/* nord50_regs - NORD-50/n Registers (register_count=16) */
static const struct iox_reg regs_nord50_regs[16] = {
	{ "(Undefined)", "Read/Write", "" }, /* off 0 */
	{ "(Undefined)", "Read/Write", "" }, /* off 1 */
	{ "(Undefined)", "Read/Write", "" }, /* off 2 */
	{ "(Undefined)", "Read/Write", "" }, /* off 3 */
	{ "(Undefined)", "Read/Write", "" }, /* off 4 */
	{ "(Undefined)", "Read/Write", "" }, /* off 5 */
	{ "(Undefined)", "Read/Write", "" }, /* off 6 */
	{ "(Undefined)", "Read/Write", "" }, /* off 7 */
	{ "(Undefined)", "Read/Write", "" }, /* off 8 */
	{ "(Undefined)", "Read/Write", "" }, /* off 9 */
	{ "(Undefined)", "Read/Write", "" }, /* off 10 */
	{ "(Undefined)", "Read/Write", "" }, /* off 11 */
	{ "(Undefined)", "Read/Write", "" }, /* off 12 */
	{ "(Undefined)", "Read/Write", "" }, /* off 13 */
	{ "(Undefined)", "Read/Write", "" }, /* off 14 */
	{ "(Undefined)", "Read/Write", "" }, /* off 15 */
};

/* octobus - Octobus Controller (PCB 3109 / 3096) (register_count=8) */
static const struct iox_reg regs_octobus[8] = {
	{ "Input: Read Data", "Read", "" }, /* off 0 */
	{ "Input: Write Data", "Write", "" }, /* off 1 */
	{ "Input: Read Status", "Read", "b0=Interrupt enable; b1=(not used); b2=FIFO not full (INVERTED: 1=space available, 0=full); b3=Ready for transfer (RFT); b4-5=Speed field; b6-7=(not used); b8-13=Station number (6-bit)" }, /* off 2 */
	{ "Input: Write Control", "Write", "b0=Interrupt enable; b1=Reserved; b2=Transmit enable; b3=Receive enable; b4=Master clear (CMMACLE); b5=Continue ACCP (CMACONT); b6=Reset; b7=Test mode" }, /* off 3 */
	{ "Output: Read Data", "Read", "" }, /* off 4 */
	{ "Output: Write Command", "Write", "" }, /* off 5 */
	{ "Output: Read Status", "Read", "b0=Interrupt enable; b1=(not used); b2=Request on; b3=Ready for transfer (SAMSON detect); b4=Error; b5=Retry counter 0; b6=Not present; b7=Busy; b8=Parity error; b9-14=(not used); b15=Master" }, /* off 6 */
	{ "Output: Write Control", "Write", "b0=Interrupt enable; b1=Reserved; b2=Transmit enable; b3=Receive enable; b4=Master clear (CMMACLE); b5=Continue ACCP (CMACONT); b6=Reset; b7=Test mode" }, /* off 7 */
};

/* memory_parity - Memory Parity Option (NORD-10 N-12 / N-42) (register_count=4) */
static const struct iox_reg regs_memory_parity[4] = {
	{ "Read Parity Error Address (PEA / TRA PEA, IOX4)", "Read", "" }, /* off 0 */
	{ "Write Data Register (IOX5)", "Write", "" }, /* off 1 */
	{ "Read Status (PES / TRA PES, IOX6)", "Read", "b0=IF - Interrupt enabled; b1=(not used); b2=F - Error during instruction fetch; b3=DMA - Error during DMA; b4=RB - Parity error right byte (bits 0-7); b5=LB - Parity error left byte (bits 8-15); b6=BLC - Parity error occurred; address and status registers locked while set" }, /* off 2 */
	{ "Write Control Register (IOX7)", "Write", "b0=Enable interrupt; b2=Activate (clear error condition, prepare for next error)" }, /* off 3 */
};

/* rack_controller - Rack Controller (boot device stub) (register_count=4) */
static const struct iox_reg regs_rack_controller[4] = {
	{ "Read Data Register", "Read", "" }, /* off 0 */
	{ "Write Data Buffer", "Write", "" }, /* off 1 */
	{ "Read Status Register", "Read", "b3=OK / ready (only defined bit)" }, /* off 2 */
	{ "Write Control Register", "Write", "" }, /* off 3 */
};

static const struct iox_devtype iox_devtypes[] = {
	{ "rtc", 4, regs_rtc },
	{ "terminal", 8, regs_terminal },
	{ "paper_tape", 4, regs_paper_tape },
	{ "paper_tape_writer", 4, regs_paper_tape_writer },
	{ "line_printer", 4, regs_line_printer },
	{ "smd", 8, regs_smd },
	{ "winchester", 8, regs_winchester },
	{ "hawk", 8, regs_hawk },
	{ "scsi", 62, regs_scsi },
	{ "floppy_dma", 8, regs_floppy_dma },
	{ "floppy_pio", 8, regs_floppy_pio },
	{ "magtape", 8, regs_magtape },
	{ "ethernet", 4, regs_ethernet },
	{ "hdlc", 16, regs_hdlc },
	{ "nd500_interface", 16, regs_nd500_interface },
	{ "nord50", 4, regs_nord50 },
	{ "nord50_regs", 16, regs_nord50_regs },
	{ "octobus", 8, regs_octobus },
	{ "memory_parity", 4, regs_memory_parity },
	{ "rack_controller", 4, regs_rack_controller },
};

/* One row per thumbwheel base.  Rows sharing a base are hardware
 * conflicts (mutually exclusive controllers). */
static const struct iox_base iox_bases[] = {
	{ 00, "RACK", &iox_devtypes[19] }, /* rack_controller: 00-03 */
	{ 04, "MEMPAR", &iox_devtypes[18] }, /* memory_parity: 04-07 */
	{ 010, "RTC1", &iox_devtypes[0] }, /* rtc: 010-013 */
	{ 014, "RTC2", &iox_devtypes[0] }, /* rtc: 014-017 */
	{ 020, "RTC3", &iox_devtypes[0] }, /* rtc: 020-023 */
	{ 030, "NORD50", &iox_devtypes[15] }, /* nord50: 030-033 */
	{ 060, "N50REG1", &iox_devtypes[16] }, /* nord50_regs: 060-077 */
	{ 060, "ND500_1", &iox_devtypes[14] }, /* nd500_interface: 060-077 */
	{ 0200, "TERM17", &iox_devtypes[1] }, /* terminal: 0200-0207 */
	{ 0210, "TERM18", &iox_devtypes[1] }, /* terminal: 0210-0217 */
	{ 0220, "TERM19", &iox_devtypes[1] }, /* terminal: 0220-0227 */
	{ 0230, "TERM20", &iox_devtypes[1] }, /* terminal: 0230-0237 */
	{ 0240, "TERM21", &iox_devtypes[1] }, /* terminal: 0240-0247 */
	{ 0250, "TERM22", &iox_devtypes[1] }, /* terminal: 0250-0257 */
	{ 0260, "TERM23", &iox_devtypes[1] }, /* terminal: 0260-0267 */
	{ 0270, "TERM24", &iox_devtypes[1] }, /* terminal: 0270-0277 */
	{ 0300, "CON", &iox_devtypes[1] }, /* terminal: 0300-0307 */
	{ 0310, "TERM2", &iox_devtypes[1] }, /* terminal: 0310-0317 */
	{ 0320, "TERM3", &iox_devtypes[1] }, /* terminal: 0320-0327 */
	{ 0330, "TERM4", &iox_devtypes[1] }, /* terminal: 0330-0337 */
	{ 0340, "TERM5", &iox_devtypes[1] }, /* terminal: 0340-0347 */
	{ 0350, "TERM6", &iox_devtypes[1] }, /* terminal: 0350-0357 */
	{ 0360, "TERM7", &iox_devtypes[1] }, /* terminal: 0360-0367 */
	{ 0370, "TERM8", &iox_devtypes[1] }, /* terminal: 0370-0377 */
	{ 0400, "PTR1", &iox_devtypes[2] }, /* paper_tape: 0400-0403 */
	{ 0404, "PTR2", &iox_devtypes[2] }, /* paper_tape: 0404-0407 */
	{ 0410, "PTP1", &iox_devtypes[3] }, /* paper_tape_writer: 0410-0413 */
	{ 0414, "PTP2", &iox_devtypes[3] }, /* paper_tape_writer: 0414-0417 */
	{ 0430, "LP1", &iox_devtypes[4] }, /* line_printer: 0430-0433 */
	{ 0434, "LP2", &iox_devtypes[4] }, /* line_printer: 0434-0437 */
	{ 0500, "HAWK1", &iox_devtypes[7] }, /* hawk: 0500-0507 */
	{ 0500, "WIN1", &iox_devtypes[6] }, /* winchester: 0500-0507 */
	{ 0510, "HAWK2", &iox_devtypes[7] }, /* hawk: 0510-0517 */
	{ 0510, "WIN2", &iox_devtypes[6] }, /* winchester: 0510-0517 */
	{ 0520, "MAG1", &iox_devtypes[11] }, /* magtape: 0520-0527 */
	{ 0530, "MAG2", &iox_devtypes[11] }, /* magtape: 0530-0537 */
	{ 0540, "SMD3", &iox_devtypes[5] }, /* smd: 0540-0547 */
	{ 0550, "SMD4", &iox_devtypes[5] }, /* smd: 0550-0557 */
	{ 0560, "ND500_5", &iox_devtypes[14] }, /* nd500_interface: 0560-0577 */
	{ 0640, "TERM33", &iox_devtypes[1] }, /* terminal: 0640-0647 */
	{ 0650, "TERM34", &iox_devtypes[1] }, /* terminal: 0650-0657 */
	{ 0660, "ND500_3", &iox_devtypes[14] }, /* nd500_interface: 0660-0677 */
	{ 0660, "TERM35", &iox_devtypes[1] }, /* terminal: 0660-0667 */
	{ 0670, "TERM36", &iox_devtypes[1] }, /* terminal: 0670-0677 */
	{ 0760, "ND500_4", &iox_devtypes[14] }, /* nd500_interface: 0760-0777 */
	{ 01060, "N50REG2", &iox_devtypes[16] }, /* nord50_regs: 01060-01077 */
	{ 01060, "ND500_2", &iox_devtypes[14] }, /* nd500_interface: 01060-01077 */
	{ 01100, "TERM37", &iox_devtypes[1] }, /* terminal: 01100-01107 */
	{ 01110, "TERM38", &iox_devtypes[1] }, /* terminal: 01110-01117 */
	{ 01120, "TERM39", &iox_devtypes[1] }, /* terminal: 01120-01127 */
	{ 01130, "TERM40", &iox_devtypes[1] }, /* terminal: 01130-01137 */
	{ 01140, "TERM41", &iox_devtypes[1] }, /* terminal: 01140-01147 */
	{ 01150, "TERM42", &iox_devtypes[1] }, /* terminal: 01150-01157 */
	{ 01160, "TERM43", &iox_devtypes[1] }, /* terminal: 01160-01167 */
	{ 01170, "TERM44", &iox_devtypes[1] }, /* terminal: 01170-01177 */
	{ 01200, "TERM25", &iox_devtypes[1] }, /* terminal: 01200-01207 */
	{ 01210, "TERM26", &iox_devtypes[1] }, /* terminal: 01210-01217 */
	{ 01220, "TERM27", &iox_devtypes[1] }, /* terminal: 01220-01227 */
	{ 01230, "TERM28", &iox_devtypes[1] }, /* terminal: 01230-01237 */
	{ 01240, "TERM29", &iox_devtypes[1] }, /* terminal: 01240-01247 */
	{ 01250, "TERM30", &iox_devtypes[1] }, /* terminal: 01250-01257 */
	{ 01260, "TERM31", &iox_devtypes[1] }, /* terminal: 01260-01267 */
	{ 01270, "TERM32", &iox_devtypes[1] }, /* terminal: 01270-01277 */
	{ 01300, "TERM9", &iox_devtypes[1] }, /* terminal: 01300-01307 */
	{ 01310, "TERM10", &iox_devtypes[1] }, /* terminal: 01310-01317 */
	{ 01320, "TERM11", &iox_devtypes[1] }, /* terminal: 01320-01327 */
	{ 01330, "TERM12", &iox_devtypes[1] }, /* terminal: 01330-01337 */
	{ 01340, "TERM13", &iox_devtypes[1] }, /* terminal: 01340-01347 */
	{ 01350, "TERM14", &iox_devtypes[1] }, /* terminal: 01350-01357 */
	{ 01360, "TERM15", &iox_devtypes[1] }, /* terminal: 01360-01367 */
	{ 01370, "TERM16", &iox_devtypes[1] }, /* terminal: 01370-01377 */
	{ 01400, "TERM45", &iox_devtypes[1] }, /* terminal: 01400-01407 */
	{ 01410, "TERM46", &iox_devtypes[1] }, /* terminal: 01410-01417 */
	{ 01420, "TERM47", &iox_devtypes[1] }, /* terminal: 01420-01427 */
	{ 01430, "TERM48", &iox_devtypes[1] }, /* terminal: 01430-01437 */
	{ 01500, "TERM49", &iox_devtypes[1] }, /* terminal: 01500-01507 */
	{ 01510, "TERM50", &iox_devtypes[1] }, /* terminal: 01510-01517 */
	{ 01520, "TERM51", &iox_devtypes[1] }, /* terminal: 01520-01527 */
	{ 01530, "TERM52", &iox_devtypes[1] }, /* terminal: 01530-01537 */
	{ 01540, "SMD1", &iox_devtypes[5] }, /* smd: 01540-01547 */
	{ 01550, "SMD2", &iox_devtypes[5] }, /* smd: 01550-01557 */
	{ 01560, "FLP-PIO1", &iox_devtypes[10] }, /* floppy_pio: 01560-01567 */
	{ 01560, "FLP1", &iox_devtypes[9] }, /* floppy_dma: 01560-01567 */
	{ 01570, "FLP-PIO2", &iox_devtypes[10] }, /* floppy_pio: 01570-01577 */
	{ 01570, "FLP2", &iox_devtypes[9] }, /* floppy_dma: 01570-01577 */
	{ 01640, "HDLC1", &iox_devtypes[13] }, /* hdlc: 01640-01657 */
	{ 01660, "HDLC2", &iox_devtypes[13] }, /* hdlc: 01660-01677 */
	{ 01700, "HDLC3", &iox_devtypes[13] }, /* hdlc: 01700-01717 */
	{ 01720, "HDLC4", &iox_devtypes[13] }, /* hdlc: 01720-01737 */
	{ 01740, "HDLC5", &iox_devtypes[13] }, /* hdlc: 01740-01757 */
	{ 0100400, "OCTO1", &iox_devtypes[17] }, /* octobus: 0100400-0100407 */
	{ 0100410, "OCTO2", &iox_devtypes[17] }, /* octobus: 0100410-0100417 */
	{ 0100420, "OCTO3", &iox_devtypes[17] }, /* octobus: 0100420-0100427 */
	{ 0100430, "OCTO4", &iox_devtypes[17] }, /* octobus: 0100430-0100437 */
	{ 0140360, "ETH1", &iox_devtypes[12] }, /* ethernet: 0140360-0140363 */
	{ 0140364, "ETH2", &iox_devtypes[12] }, /* ethernet: 0140364-0140367 */
	{ 0140370, "ETH3", &iox_devtypes[12] }, /* ethernet: 0140370-0140373 */
	{ 0140374, "ETH4", &iox_devtypes[12] }, /* ethernet: 0140374-0140377 */
	{ 0144300, "SCSI1", &iox_devtypes[8] }, /* scsi: 0144300-0144375 */
	{ 0144400, "SCSI2", &iox_devtypes[8] }, /* scsi: 0144400-0144475 */
	{ 0144500, "SCSI3", &iox_devtypes[8] }, /* scsi: 0144500-0144575 */
	{ 0144600, "SCSI4", &iox_devtypes[8] }, /* scsi: 0144600-0144675 */
};

#define IOX_NBASES (int)(sizeof(iox_bases) / sizeof(iox_bases[0]))

/*
 * Look up an IOX address.  Scans the base table for every base where
 *   base <= addr < base + register_count
 * and resolves regs[addr-base].  When more than one device type claims
 * the address (a hardware conflict), all matching device names are
 * listed, separated by '/'.  The register name/direction/bits come from
 * the first matching device that has a DEFINED register at that offset.
 *
 * Returns a pointer to a static result (single-threaded tool), or NULL
 * if no device claims the address.
 */
const struct iox_device *
iox_lookup(int addr)
{
	static char namebuf[256];
	static struct iox_device result;
	int i, off, nmatch;
	const struct iox_reg *chosen;

	namebuf[0] = '\0';
	chosen = NULL;
	nmatch = 0;

	for (i = 0; i < IOX_NBASES; i++) {
		const struct iox_base *b = &iox_bases[i];
		const struct iox_devtype *dt = b->dev;
		if (addr < b->base || addr >= b->base + dt->register_count)
			continue;
		off = addr - b->base;

		/* Append this device name to the (possibly combined) list. */
		if (nmatch > 0 &&
		    strlen(namebuf) + 1 + strlen(b->name) + 1 < sizeof(namebuf))
			(void)strcat(namebuf, "/");
		if (strlen(namebuf) + strlen(b->name) + 1 < sizeof(namebuf))
			(void)strcat(namebuf, b->name);
		nmatch++;

		/* Prefer the first match with a defined register at off. */
		if (chosen == NULL && dt->regs[off].regname != NULL)
			chosen = &dt->regs[off];
	}

	if (nmatch == 0)
		return NULL;

	result.address = addr;
	result.device = namebuf;
	if (chosen != NULL) {
		result.regname = chosen->regname;
		result.direction = chosen->direction;
		result.bits = chosen->bits;
	} else {
		/* Address is inside a device window but that offset is
		 * undefined/reserved in the spec. */
		result.regname = "(undefined register)";
		result.direction = "";
		result.bits = "";
	}
	return &result;
}

