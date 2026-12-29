# Single source of truth: keys, parts and nets
ROW_GPIO=[4,5,6,7,15,16,17,18,8]   # physical key rows, top to bottom
COL_GPIO=[14,13,12,11,10,9]          # physical key columns, left to right
ROW_SPACING=25.4   # MEASURE the real board
C6=[-29.9,-18.3,-7.2,4.0,15.7,27.3]; D6=[-30.4,-18.7,-7.3,4.0,15.3,26.7]; F5=[-29.9,-15.3,-1.6,12.4,25.7]
# (name,x from board centre,y from top edge), front photo of the fx-880BTG, rescaled to caliper readings
keys=[]
X6=[round(11.33*(i-2.5),2) for i in range(6)]; X5=[round(13.80*(i-2),2) for i in range(5)]; Y0=5.0
def key(n,x,dy): keys.append((n,x,round(Y0+dy*0.979,2)))
key("ON",X6[0],0); key("HOME",X6[1],0); key("UP",X6[3],0.26); key("PGUP",X6[5],0.6)
for n,x,dy in zip(["SETTINGS","BACK","LEFT","OK","RIGHT","PGDN"],X6,[10.6]*5+[10.07]): key(n,x,dy)
key("SHIFT",X6[0],22.83); key("VARIABLE",X6[1],22.83); key("FUNCTION",X6[2],22.83); key("DOWN",X6[3],20.67); key("CATALOG",X6[4],22.83); key("TOOLS",X6[5],22.83)
for dy,row in [(32.9,"X FRAC SQRT POWER SQUARE LOG"),(42.98,"ANS SIN COS TAN ( )")]:
    for n,x in zip(row.split(),X6): key(n,x,dy)
for dy,row in [(54.43,"7 8 9 DEL AC"),(66.15,"4 5 6 * /"),(78.03,"1 2 3 + -"),(89.83,"0 . EXP FORMAT EXE")]:
    for n,x in zip(row.split(),X5): key(n,x,dy)
assert len(keys)==48
RC=[]
for r,cnt_ in enumerate([4,6,6,6,6,5,5,5,5]):
    cols={4:[0,1,3,5],6:[0,1,2,3,4,5],5:[0,1,2,4,5]}[cnt_]
    RC+=[(r,c) for c in cols]
gpio_net={**{g:f"ROW{i}" for i,g in enumerate(ROW_GPIO)},**{g:f"COL{i}" for i,g in enumerate(COL_GPIO)},
          42:"LCD_SCK",41:"LCD_MOSI",40:"LCD_CS",39:"LCD_DC",38:"LCD_RST",1:"VBAT_SENSE"}
# ESP32-S3-WROOM-1 module pin number -> GPIO
PIN_IO={4:4,5:5,6:6,7:7,8:15,9:16,10:17,11:18,12:8,13:19,14:20,15:3,16:46,17:9,18:10,19:11,20:12,21:13,22:14,
        23:21,24:47,25:48,26:45,27:0,28:35,29:36,30:37,31:38,32:39,33:40,34:41,35:42,38:2,39:1}
gpio_net.update({19:"USB_DM",20:"USB_DP",0:"BOOT"})
MODULE={"1":"GND","2":"3V3","3":"EN","40":"GND","41":"GND",**{str(p):gpio_net[g] for p,g in PIN_IO.items() if g in gpio_net}}
parts={}
import os
MY=float(os.environ.get("MY","40.5"))
def add(ref,val,lib,fp,sym,nets,pos,rot=0,back=True): parts[ref]=(val,lib,fp,sym,nets,pos,rot,back)
for i,(n,x,y) in enumerate(keys):
    k=i+1; r,c=RC[i]
    add(f"SW{k}",n,None,"DOME","Switch:SW_Push",{"1":f"COL{c}","2":f"KEY{k}"},(x,y),0,False)
    add(f"D{k}","1N4148W","Diode_SMD","D_SOD-123","Device:D",{"1":f"ROW{r}","2":f"KEY{k}"},(x,y+4.5))
add("U2","ESP32-S3-WROOM-1-N16R8","RF_Module","ESP32-S3-WROOM-1","RF_Module:ESP32-S3-WROOM-1",MODULE,(0,MY),0,True)
add("J3","LCD GND 3V3 SCK MOSI CS DC RST",None,"PADS","Connector_Generic:Conn_01x07",
    dict(zip("1234567",["GND","3V3","LCD_SCK","LCD_MOSI","LCD_CS","LCD_DC","LCD_RST"])),(0,9.0))
add("J4","From TP4056 OUT+ OUT-",None,"PADS","Connector_Generic:Conn_01x02",{"1":"BAT+","2":"GND"},(-24,9.0))
add("J5","Power switch",None,"PADS","Connector_Generic:Conn_01x02",{"1":"BAT+","2":"BAT_SW"},(24,9.0))
USBX,USBY=6.9,96.35   # bottom edge, between the EXP and FORMAT keys
add("J7","USB-C HRO TYPE-C-31-M-12","Connector_USB","USB_C_Receptacle_HRO_TYPE-C-31-M-12","Connector:USB_C_Receptacle_USB2.0_14P",
    {"A1":"GND","A12":"GND","B1":"GND","B12":"GND","S1":"GND","A5":"CC1","B5":"CC2","A4":"VBUS","A9":"VBUS","B4":"VBUS","B9":"VBUS","A6":"USB_DP","B6":"USB_DP","A7":"USB_DM","B7":"USB_DM"},(USBX,USBY))
add("S1","BOOT","Button_Switch_SMD","SW_Push_1P1T_NO_CK_KMR2","Switch:SW_Push",{"1":"BOOT","2":"GND"},(-5,64))
add("S2","RESET","Button_Switch_SMD","SW_Push_1P1T_NO_CK_KMR2","Switch:SW_Push",{"1":"EN","2":"GND"},(5,64))
add("U1","HT7333","Package_TO_SOT_SMD","SOT-89-3","Connector_Generic:Conn_01x03",{"1":"GND","2":"BAT_SW","3":"3V3"},(22,18))
C="C_0805_2012Metric"; R="R_0805_2012Metric"
add("C1","10uF","Capacitor_SMD",C,"Device:C",{"1":"BAT_SW","2":"GND"},(28,18))
add("C2","10uF","Capacitor_SMD",C,"Device:C",{"1":"3V3","2":"GND"},(12,MY-7))
add("C3","100nF","Capacitor_SMD",C,"Device:C",{"1":"3V3","2":"GND"},(12,MY-4))
add("R1","100k","Resistor_SMD",R,"Device:R",{"1":"BAT_SW","2":"VBAT_SENSE"},(-18,18))
add("R2","100k","Resistor_SMD",R,"Device:R",{"1":"VBAT_SENSE","2":"GND"},(-24,18))
add("C4","1uF","Capacitor_SMD",C,"Device:C",{"1":"EN","2":"GND"},(12,MY+3))
add("R3","10k","Resistor_SMD",R,"Device:R",{"1":"3V3","2":"EN"},(12,MY))
add("R4","5.1k","Resistor_SMD",R,"Device:R",{"1":"CC1","2":"GND"},(USBX+2.5,88))
add("R5","5.1k","Resistor_SMD",R,"Device:R",{"1":"CC2","2":"GND"},(USBX-2.5,88))
