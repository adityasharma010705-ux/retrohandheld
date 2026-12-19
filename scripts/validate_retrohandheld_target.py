#!/usr/bin/env python3
"""Validate the enabled RetroHandheld GPIO profile and pinned upstream source."""
import json, re, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CONFIG=ROOT/"retro-go-overlay/target/retrohandheld/config.h"
PROFILE=ROOT/"retro-go-overlay/target.json"
PIN=ROOT/"retro-go-overlay/upstream.json"
def fail(msg):
    print("ERROR: "+msg,file=sys.stderr); raise SystemExit(1)
def macro(config,name):
    prefix = "#define " + name + " "
    for line in config.splitlines():
        stripped = line.strip()
        if stripped.startswith(prefix):
            return stripped[len(prefix):].split()[0]
    fail(name+" missing")
def main():
    for p in (CONFIG,PROFILE,PIN):
        if not p.is_file() or not p.stat().st_size: fail("missing "+str(p))
    c=CONFIG.read_text(); profile=json.loads(PROFILE.read_text()); pin=json.loads(PIN.read_text())
    required={
      "RH_HARDWARE_WIRING_CONFIRMED":"1","RH_DISPLAY_TEST_ONLY":"0",
      "RH_TOUCH_TEST_ONLY":"0","RH_TOUCH_ONLY_TEST":"0",
      "RG_GPIO_LCD_MOSI":"11","RG_GPIO_LCD_CLK":"12","RG_GPIO_LCD_CS":"10",
      "RG_GPIO_LCD_DC":"9","RG_GPIO_LCD_RST":"8","RG_GPIO_LCD_MISO":"(-1)","RG_GPIO_TOUCH_CS":"(-1)",
      "RG_GPIO_SDSPI_MISO":"39","RG_GPIO_SDSPI_MOSI":"40","RG_GPIO_SDSPI_CLK":"38","RG_GPIO_SDSPI_CS":"41",
      "RG_GPIO_PCF8574_SDA":"6","RG_GPIO_PCF8574_SCL":"21",
      "RG_GPIO_JOYSTICK_L_SW":"14","RG_GPIO_JOYSTICK_R_SW":"15",
      "RG_GPIO_BTN_L3":"(-1)","RG_GPIO_BTN_R3":"(-1)",
      "RG_GPIO_SND_I2S_BCK":"16","RG_GPIO_SND_I2S_WS":"17","RG_GPIO_SND_I2S_DATA":"18",
      "RG_ADC_JOYSTICK_LX":"ADC_CHANNEL_0","RG_ADC_JOYSTICK_LY":"ADC_CHANNEL_1",
      "RG_ADC_JOYSTICK_RX":"ADC_CHANNEL_3","RG_ADC_JOYSTICK_RY":"ADC_CHANNEL_4"}
    for k,v in required.items():
        if macro(c,k)!=v: fail(f"{k} expected {v}, got {macro(c,k)}")
    performance={
      "RG_SCREEN_WIDTH":"480","RG_SCREEN_HEIGHT":"320",
      "RG_SCREEN_SPEED":"SPI_MASTER_FREQ_40M",
      "RG_SCREEN_PARTIAL_UPDATES":"0",
      "RG_AUDIO_USE_INT_DAC":"0","RG_AUDIO_USE_EXT_DAC":"1",
    }
    for k,v in performance.items():
        if macro(c,k)!=v: fail(f"{k} expected {v}, got {macro(c,k)}")
    if profile.get("hardware_flash_allowed") is not False: fail("automatic hardware flashing must remain disabled pending on-device validation")
    if profile.get("hardware_status") != "RUNTIME_ENABLED_BUILD_PENDING_DEVICE_VALIDATION": fail("runtime profile status mismatch")
    if profile.get("touch",{}).get("enabled") is not False: fail("touch controls must remain disabled")
    if profile.get("touch",{}).get("cs_gpio") is not None or profile.get("touch",{}).get("data_out_gpio") is not None: fail("touchscreen pins must remain disconnected")
    if profile.get("gpio",{}).get("usb_native")!={"d_minus":19,"d_plus":20,"reserved":True}: fail("native USB pins must stay reserved")
    expanders=profile.get("input",{}).get("expanders",[])
    if len(expanders)!=2 or expanders[0].get("address")!="0x20" or expanders[1].get("address")!="0x21": fail("dual expander map invalid")
    if expanders[1].get("pins",[])[-1]!="QUICK_MENU": fail("PCF #2 P7 Quick Menu missing")
    if not re.fullmatch(r"[0-9a-f]{40}",pin.get("commit","")): fail("upstream commit pin invalid")
    if pin.get("license")!="GPL-2.0": fail("upstream GPL attribution missing")
    print("RetroHandheld GPIO candidate validated; hardware runtime remains safely gated.")
if __name__=="__main__": main()
