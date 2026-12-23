"""Rev A part table: one entry per component, with the net on every pin.

Pins are keyed by number, or by name where a symbol repeats a name (GND).
NC marks a pin that is intentionally unconnected. The schematic generator
rejects any pin that is missing from this table.
"""

PROJECT = "totoro-rev-a"
NC = None

R0402 = "Resistor_SMD:R_0402_1005Metric"
C0402 = "Capacitor_SMD:C_0402_1005Metric"
C0603 = "Capacitor_SMD:C_0603_1608Metric"
R0603 = "Resistor_SMD:R_0603_1608Metric"


def R(ref, value, a, b, group, fp=R0402, mpn=""):
    return dict(ref=ref, lib="Device", symbol="R", value=value, footprint=fp,
                nets={"1": a, "2": b}, group=group, mpn=mpn)


def C(ref, value, a, b, group, fp=C0402):
    return dict(ref=ref, lib="Device", symbol="C", value=value, footprint=fp,
                nets={"1": a, "2": b}, group=group)


def TP(ref, net, group):
    return dict(ref=ref, lib="Connector", symbol="TestPoint", value=net,
                footprint="TestPoint:TestPoint_Pad_D1.0mm", nets={"1": net}, group=group,
                no_bom=True)


def FLAG(ref, net):
    return dict(ref=ref, lib="power", symbol="PWR_FLAG", value="PWR_FLAG",
                footprint="", nets={"1": net}, group="flags", no_bom=True, no_board=True)


PARTS = [
    # --- Power: 3xAAA and USB OR-ed into VSYS, buck-boost to 3V3 ---------------
    dict(ref="BT1", lib="Device", symbol="Battery", value="3xAAA",
         footprint="Battery:BatteryHolder_Keystone_2479_3xAAA", mpn="Keystone 2479",
         hand_solder=True,  # back-side THT: two joints, saves double-sided assembly
         nets={"1": "BAT_RAW", "2": "GND"}, group="power"),
    dict(ref="D1", lib="Device", symbol="D_Schottky", value="B5819W",
         footprint="Diode_SMD:D_SOD-123", mpn="B5819W",
         nets={"1": "VSYS", "2": "BAT_RAW"}, group="power"),
    dict(ref="D2", lib="Device", symbol="D_Schottky", value="B5819W",
         footprint="Diode_SMD:D_SOD-123", mpn="B5819W",
         nets={"1": "VSYS", "2": "VBUS"}, group="power"),
    dict(ref="U2", lib="Regulator_Switching", symbol="TPS63001", value="TPS63001DRCR",
         footprint="Package_SON:Texas_DRC0010J_ThermalVias", mpn="TPS63001DRCR",
         nets={"1": "3V3", "2": "SW2", "3": "GND", "4": "SW1", "5": "VSYS", "6": "VSYS",
               "7": "GND", "8": "VINA", "9": "GND", "10": "3V3", "11": "GND"}, group="power"),
    dict(ref="L1", lib="Device", symbol="L", value="1.5uH",
         footprint="Inductor_SMD:L_Taiyo-Yuden_NR-30xx", mpn="ANR3015T1R5N",
         nets={"1": "SW1", "2": "SW2"}, group="power"),
    R("R1", "100", "VSYS", "VINA", "power"),
    C("C1", "100nF", "VINA", "GND", "power"),
    C("C2", "10uF", "VSYS", "GND", "power", C0603),
    C("C3", "22uF", "3V3", "GND", "power", C0603),
    C("C4", "22uF", "3V3", "GND", "power", C0603),
    R("R2", "1M", "BAT_RAW", "BAT_ADC", "power"),
    R("R3", "1M", "BAT_ADC", "GND", "power"),
    C("C5", "100nF", "BAT_ADC", "GND", "power"),
    TP("TP1", "VSYS", "power"),
    TP("TP2", "3V3", "power"),
    TP("TP3", "GND", "power"),
    TP("TP4", "BAT_RAW", "power"),

    # --- USB-C ----------------------------------------------------------------
    dict(ref="J1", lib="Connector", symbol="USB_C_Receptacle_USB2.0_16P", value="USB-C",
         footprint="Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12", mpn="HRO TYPE-C-31-M-12",
         nets={"VBUS": "VBUS", "GND": "GND", "CC1": "CC1", "CC2": "CC2", "D+": "USB_DP",
               "D-": "USB_DM", "SBU1": NC, "SBU2": NC, "SHIELD": "GND"}, group="usb"),
    R("R4", "5.1k", "CC1", "GND", "usb"),
    R("R5", "5.1k", "CC2", "GND", "usb"),
    dict(ref="U3", lib="Power_Protection", symbol="USBLC6-2SC6", value="USBLC6-2SC6",
         footprint="Package_TO_SOT_SMD:SOT-23-6", mpn="USBLC6-2SC6", lcsc="C7519",
         nets={"1": "USB_DP", "6": "USB_DP", "3": "USB_DM", "4": "USB_DM", "5": "VBUS",
               "2": "GND"}, group="usb"),
    C("C6", "1uF", "VBUS", "GND", "usb"),

    # --- ESP32-S3 ---------------------------------------------------------------
    dict(ref="U1", lib="RF_Module", symbol="ESP32-S3-WROOM-1", value="ESP32-S3-WROOM-1-N16R8",
         footprint="RF_Module:ESP32-S3-WROOM-1", mpn="ESP32-S3-WROOM-1-N16R8",
         nets={"1": "GND", "40": "GND", "41": "GND", "2": "3V3", "3": "EN",
               "4": "BAT_ADC", "5": "BTN_LEFT", "6": "BTN_MODE", "7": "BTN_RIGHT",
               "8": "BTN_HOME", "9": "IMU_INT1", "10": "IMU_INT2", "11": "TOUCH_INT",
               "12": "CTP_SDA", "13": "USB_DM", "14": "USB_DP", "15": "RTC_INT", "16": NC,
               "17": "TFT_DC", "18": "TFT_CS", "19": "SPI_MOSI", "20": "SPI_SCK",
               "21": "CTP_SCL", "22": "TFT_RST", "23": "BL_PWM", "24": "DISP_PWR_EN",
               "25": "GPIO48", "26": NC, "27": "BOOT", "28": NC, "29": NC, "30": NC,
               "31": "CTP_RST", "32": "I2S_BCLK", "33": "I2S_LRCLK", "34": "I2S_DIN",
               "35": "AMP_EN", "36": "UART_RX", "37": "UART_TX", "38": "I2C_SCL",
               "39": "I2C_SDA"}, group="mcu"),
    C("C7", "22uF", "3V3", "GND", "mcu", C0603),
    C("C8", "100nF", "3V3", "GND", "mcu"),
    R("R6", "10k", "3V3", "EN", "mcu"),
    C("C9", "1uF", "EN", "GND", "mcu"),
    R("R7", "10k", "3V3", "BOOT", "mcu"),
    dict(ref="SW1", lib="Switch", symbol="SW_Push", value="RESET",
         footprint="Button_Switch_SMD:SW_SPST_PTS810", mpn="PTS810SJM250SMTRLFS",
         nets={"1": "EN", "2": "GND"}, group="mcu"),
    dict(ref="SW2", lib="Switch", symbol="SW_Push", value="BOOT",
         footprint="Button_Switch_SMD:SW_SPST_PTS810", mpn="PTS810SJM250SMTRLFS",
         nets={"1": "BOOT", "2": "GND"}, group="mcu"),
    TP("TP5", "UART_TX", "mcu"),
    TP("TP6", "UART_RX", "mcu"),
    TP("TP7", "GPIO48", "mcu"),

    # --- Buttons ------------------------------------------------------------------
    dict(ref="SW3", lib="Switch", symbol="SW_Push", value="LEFT",
         footprint="Button_Switch_SMD:SW_SPST_PTS645", mpn="PTS645SM43SMTR92LFS",
         nets={"1": "BTN_LEFT", "2": "GND"}, group="buttons"),
    dict(ref="SW4", lib="Switch", symbol="SW_Push", value="MODE",
         footprint="Button_Switch_SMD:SW_SPST_PTS645", mpn="PTS645SM43SMTR92LFS",
         nets={"1": "BTN_MODE", "2": "GND"}, group="buttons"),
    dict(ref="SW5", lib="Switch", symbol="SW_Push", value="RIGHT",
         footprint="Button_Switch_SMD:SW_SPST_PTS645", mpn="PTS645SM43SMTR92LFS",
         nets={"1": "BTN_RIGHT", "2": "GND"}, group="buttons"),
    dict(ref="SW6", lib="Switch", symbol="SW_Push", value="HOME",
         footprint="Button_Switch_SMD:SW_SPST_PTS645", mpn="PTS645SM43SMTR92LFS",
         nets={"1": "BTN_HOME", "2": "GND"}, group="buttons"),
    R("R8", "100k", "3V3", "BTN_LEFT", "buttons"),
    R("R9", "100k", "3V3", "BTN_MODE", "buttons"),
    R("R10", "100k", "3V3", "BTN_RIGHT", "buttons"),
    R("R21", "100k", "3V3", "BTN_HOME", "buttons"),

    # --- Display: load switch, LCD and touch flex connectors, backlight -----------
    dict(ref="U4", lib="Power_Management", symbol="TPS22917DBV", value="TPS22917DBVR",
         footprint="Package_TO_SOT_SMD:SOT-23-6", mpn="TPS22917DBVR",
         nets={"1": "3V3", "2": "GND", "3": "DISP_PWR_EN", "4": NC, "5": NC,
               "6": "DISP_3V3"}, group="display"),
    R("R11", "100k", "DISP_PWR_EN", "GND", "display"),
    C("C10", "1uF", "3V3", "GND", "display"),
    C("C11", "10uF", "DISP_3V3", "GND", "display", C0603),
    C("C12", "100nF", "DISP_3V3", "GND", "display"),
    dict(ref="J2", lib="Connector_Generic_MountingPin", symbol="Conn_01x14_MountingPin",
         value="ER-TFT020-3 LCD", mpn="Hirose FH12-14S-0.5SH",
         footprint="Connector_FFC-FPC:Hirose_FH12-14S-0.5SH_1x14-1MP_P0.50mm_Horizontal",
         nets={"1": NC, "2": "GND", "3": "BL_K", "4": "BL_A", "5": "GND", "6": "TFT_RST",
               "7": "TFT_DC", "8": "SPI_MOSI", "9": "SPI_SCK", "10": "DISP_3V3",
               "11": "DISP_3V3", "12": "TFT_CS", "13": "GND", "14": NC, "MP": "GND"},
         group="display"),
    dict(ref="J3", lib="Connector_Generic_MountingPin", symbol="Conn_01x06_MountingPin",
         value="ER-TPC020-3 touch", mpn="Hirose FH12-6S-0.5SH",
         footprint="Connector_FFC-FPC:Hirose_FH12-6S-0.5SH_1x06-1MP_P0.50mm_Horizontal",
         nets={"1": "DISP_3V3", "2": "GND", "3": "CTP_RST", "4": "CTP_SCL", "5": "CTP_SDA",
               "6": "TOUCH_INT", "MP": "GND"}, group="display"),
    R("R12", "4.7k", "DISP_3V3", "CTP_SDA", "display"),
    R("R13", "4.7k", "DISP_3V3", "CTP_SCL", "display"),
    R("R14", "10k", "DISP_3V3", "TOUCH_INT", "display"),
    R("R15", "4.7", "DISP_3V3", "BL_A", "display", R0603),
    dict(ref="Q1", lib="Transistor_FET", symbol="AO3400A", value="AO3400A",
         footprint="Package_TO_SOT_SMD:SOT-23", mpn="AO3400A",
         nets={"1": "BL_PWM", "2": "GND", "3": "BL_K"}, group="display"),
    R("R16", "100k", "BL_PWM", "GND", "display"),

    # --- Sensors: RTC and IMU on I2C bus 1 ---------------------------------------
    dict(ref="U5", lib="Timer_RTC", symbol="DS3231MZ", value="DS3231MZ+",
         footprint="Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", mpn="DS3231MZ+TRL",
         nets={"1": NC, "2": "3V3", "3": "RTC_INT", "4": NC, "5": "GND", "6": "GND",
               "7": "I2C_SDA", "8": "I2C_SCL"}, group="sensors"),
    C("C13", "100nF", "3V3", "GND", "sensors"),
    R("R17", "10k", "3V3", "RTC_INT", "sensors"),
    dict(ref="U6", lib="Sensor_Motion", symbol="LSM6DSL", value="LSM6DSLTR",
         footprint="Package_LGA:LGA-14_3x2.5mm_P0.5mm_LayoutBorder3x4y", mpn="LSM6DSLTR",
         nets={"1": "GND", "2": "GND", "3": "GND", "4": "IMU_INT1", "5": "3V3", "6": "GND",
               "7": "GND", "8": "3V3", "9": "IMU_INT2", "10": NC, "11": NC, "12": "3V3",
               "13": "I2C_SCL", "14": "I2C_SDA"}, group="sensors",
         pin_types={"1": "passive", "2": "passive", "3": "passive"}),  # strapped to GND
    C("C14", "100nF", "3V3", "GND", "sensors"),
    C("C15", "100nF", "3V3", "GND", "sensors"),
    R("R18", "4.7k", "3V3", "I2C_SDA", "sensors"),
    R("R19", "4.7k", "3V3", "I2C_SCL", "sensors"),

    # --- Audio ----------------------------------------------------------------------
    dict(ref="U7", lib="Audio", symbol="MAX98357A", value="MAX98357AETE+T",
         footprint="Package_DFN_QFN:TQFN-16-1EP_3x3mm_P0.5mm_EP1.23x1.23mm",
         mpn="MAX98357AETE+T",
         nets={"1": "I2S_DIN", "2": NC, "3": "GND", "4": "AMP_EN", "5": NC, "6": NC,
               "7": "VSYS", "8": "VSYS", "9": "SPK_P", "10": "SPK_N", "11": "GND",
               "12": NC, "13": NC, "14": "I2S_LRCLK", "15": "GND", "16": "I2S_BCLK",
               "17": "GND"}, group="audio",
         pin_types={"17": "passive"}),  # exposed ground pad
    C("C16", "10uF", "VSYS", "GND", "audio", C0603),
    C("C17", "100nF", "VSYS", "GND", "audio"),
    R("R20", "100k", "AMP_EN", "GND", "audio"),
    dict(ref="J4", lib="Connector_Generic_MountingPin", symbol="Conn_01x02_MountingPin",
         value="Speaker 8R 1W", mpn="JST SM02B-SRSS-TB",
         footprint="Connector_JST:JST_SH_SM02B-SRSS-TB_1x02-1MP_P1.00mm_Horizontal",
         nets={"1": "SPK_P", "2": "SPK_N", "MP": NC}, group="audio"),

    # --- Mechanical -----------------------------------------------------------------
    *[dict(ref=f"H{i}", lib="Mechanical", symbol="MountingHole", value="M2",
           footprint="MountingHole:MountingHole_2.2mm_M2", nets={}, group="mech", no_bom=True)
      for i in range(1, 3)],

    # --- ERC power flags for nets fed only through passives ---------------------------
    FLAG("#FLG01", "GND"),
    FLAG("#FLG02", "VSYS"),
    FLAG("#FLG03", "VINA"),
]

# LCSC numbers for JLCPCB assembly, checked for stock on 2026-12-22. Passives
# are JLC "basic" parts (no feeder fee); the rest are "extended".
LCSC_PASSIVE = {
    ("100", R0402): "C25076", ("4.7k", R0402): "C25900", ("5.1k", R0402): "C25905",
    ("10k", R0402): "C25744", ("100k", R0402): "C25741", ("1M", R0402): "C26083",
    ("4.7", R0603): "C23164",
    ("100nF", C0402): "C1525", ("1uF", C0402): "C52923",
    ("10uF", C0603): "C19702", ("22uF", C0603): "C59461",
}
LCSC_BY_MPN = {
    "Keystone 2479": "C5370880", "B5819W": "C8598", "TPS63001DRCR": "C28060",
    "ANR3015T1R5N": "C7497056", "HRO TYPE-C-31-M-12": "C165948",
    "ESP32-S3-WROOM-1-N16R8": "C2913202", "PTS810SJM250SMTRLFS": "C116501",
    "PTS645SM43SMTR92LFS": "C221880", "TPS22917DBVR": "C2681320",
    "Hirose FH12-14S-0.5SH": "C5378715", "Hirose FH12-6S-0.5SH": "C202118",
    "AO3400A": "C20917", "DS3231MZ+TRL": "C107410", "LSM6DSLTR": "C126672",
    "MAX98357AETE+T": "C910544", "JST SM02B-SRSS-TB": "C160402",
}
for _p in PARTS:
    if _p.get("no_bom"):
        continue
    _code = LCSC_BY_MPN.get(_p.get("mpn")) or LCSC_PASSIVE.get((_p["value"], _p["footprint"]))
    if _p.setdefault("lcsc", _code) is None:
        raise SystemExit(f"{_p['ref']}: no LCSC number")
