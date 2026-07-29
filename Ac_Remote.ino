#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>

#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Hitachi.h>

ESP8266WebServer server(80);

const char* ssid = "JMJBP_ATL";
const char* password = "MyDavDan1225";

const uint16_t IR_PIN = 14;

IRHitachiAc1 ac(IR_PIN);

/* ================== PACKETS ================== */

// Swing ON packet
uint8_t swingOnState[13] = {
0xB2,0xAE,0x4D,0x51,0x3C,0x61,
0xE4,0x00,0x00,0x00,0x00,0x65,0xE4
};

// Power-Save baseline packet
uint8_t baseState[13] = {
0xB2,0xAE,0x4D,0x51,0xF0,0x61,
0xE4,0x00,0x00,0x00,0x00,0x20,0xD8
};

// NORMAL mode packet (Sleep OFF)
uint8_t normalModeState[13] = {
0xB2,0xAE,0x4D,0x51,0xF0,0x61,
0xE4,0x00,0x00,0x00,0x00,0x20,0xD8
};

// OFF timer 30 min (Swing OFF version)
uint8_t offTimer30[13] = {
0xB2,0xAE,0x4D,0x51,0xF0,0x61,
0xE4,0x78,0x00,0x00,0x00,0x24,0x34
};

// ON timer 30 min
uint8_t onTimer30[13] = {
0xB2,0xAE,0x4D,0x51,0xF0,0x61,
0xE4,0x00,0x00,0x78,0x00,0x24,0x34
};


/* ================== STATE ================== */

int temp = 27;
bool powerState = true;
bool swingState = false;
int modeState = 0;      // 0=cool,1=dry
int powerMode = 1;      // 0=normal,1=powersave,2=auto-off

unsigned long timerStart = 0;
int timerMinutes = 0;
int timerType = 0;      // 0 none,1 off,2 on


/* ================== EEPROM ================== */

void saveState() {
EEPROM.write(0,temp);
EEPROM.write(1,powerState);
EEPROM.write(2,swingState);
EEPROM.write(3,modeState);
EEPROM.write(4,powerMode);
EEPROM.write(5,timerType);
EEPROM.write(6,timerMinutes);
EEPROM.commit();
}

void loadState() {

temp = EEPROM.read(0);
if(temp<18 || temp>30) temp=27;

powerState = EEPROM.read(1);
swingState = EEPROM.read(2);
modeState = EEPROM.read(3);
powerMode = EEPROM.read(4);
timerType = EEPROM.read(5);
timerMinutes = EEPROM.read(6);

}


/* ================== APPLY SETTINGS ================== */

void applyState() {

if(powerMode==0)
ac.setRaw(normalModeState);
else
ac.setRaw(baseState);

if(modeState==0)
ac.setMode(kHitachiAcCool);
else
ac.setMode(kHitachiAcDry);

ac.setTemp(temp);

if(powerMode==1)
ac.setSleep(2);

if(powerMode==2)
ac.setSleep(6);

if(powerState)
ac.on();
else
ac.off();

ac.send();

/* apply swing after base packet */
if(swingState){
ac.setRaw(swingOnState);
ac.send();
}

}


/* ================== TIMER DISPLAY ================== */

String timerString() {

if(timerType==0) return "NONE";

unsigned long elapsed =
(millis()-timerStart)/60000;

int remaining =
timerMinutes-elapsed;

if(remaining<0) remaining=0;

String result="";

if(timerType==1)
result="OFF in ";

if(timerType==2)
result="ON in ";

result+=remaining;
result+=" min";

return result;
}


/* ================== WEBPAGE ================== */

void sendPage() {

String page="<!DOCTYPE html><html><head>";
page+="<meta name='viewport' content='width=device-width'>";
page+="<style>";

page+="body{background:#111;color:white;";
page+="text-align:center;font-family:Arial;}";

page+="button{width:85%;height:60px;";
page+="font-size:22px;margin:8px;";
page+="border-radius:12px;border:none;}";

page+="</style></head><body>";

page+="<h2>Status: ";
page+=(powerState?"ON":"OFF");
page+="</h2>";

page+="Mode: ";
page+=(modeState==0?"COOL":"DRY");

page+="<br>Temp: ";
page+=temp;
page+=" degC";

page+="<br>Power Mode: ";

if(powerMode==0) page+="NORMAL";
if(powerMode==1) page+="POWER-SAVE";
if(powerMode==2) page+="AUTO-OFF";

page+="<br>Swing: ";
page+=(swingState?"ON":"OFF");

page+="<br>Timer: ";
page+=timerString();

page+="<br><br>";

page+="<button onclick=\"fetch('/power')\">POWER</button>";
page+="<button onclick=\"fetch('/tempup')\">TEMP +</button>";
page+="<button onclick=\"fetch('/tempdown')\">TEMP -</button>";
page+="<button onclick=\"fetch('/mode')\">MODE</button>";
page+="<button onclick=\"fetch('/swing')\">SWING</button>";
page+="<button onclick=\"fetch('/pmode')\">POWER MODE</button>";

page+="<button onclick=\"fetch('/offtimer')\">OFF TIMER +30</button>";
page+="<button onclick=\"fetch('/ontimer')\">ON TIMER +30</button>";
page+="<button onclick=\"fetch('/cleartimer')\">CLEAR TIMER</button>";

page+="<script>setTimeout(()=>location.reload(),2000);</script>";

page+="</body></html>";

server.send(200,"text/html",page);
}


/* ================== SETUP ================== */

void setup(){

Serial.begin(115200);

EEPROM.begin(20);

loadState();

ac.begin();

WiFi.begin(ssid,password);

while(WiFi.status()!=WL_CONNECTED)
delay(500);

Serial.println(WiFi.localIP());

server.on("/",sendPage);


/* POWER */

server.on("/power",[]{
powerState=!powerState;
applyState();
saveState();
sendPage();
});


/* TEMP */

server.on("/tempup",[]{
if(temp<30) temp++;
applyState();
saveState();
sendPage();
});

server.on("/tempdown",[]{
if(temp>18) temp--;
applyState();
saveState();
sendPage();
});


/* MODE */

server.on("/mode",[]{
modeState=!modeState;
applyState();
saveState();
sendPage();
});


/* SWING */

server.on("/swing",[]{

swingState=!swingState;

/* preserve timer while toggling swing */

if(timerType==1){
ac.setRaw(offTimer30);
ac.send();
}
else if(timerType==2){
ac.setRaw(onTimer30);
ac.send();
}
else{
applyState();
}

saveState();
sendPage();

});


/* POWER MODE */

server.on("/pmode",[]{

powerMode++;

if(powerMode>2)
powerMode=0;

applyState();

saveState();
sendPage();

});


/* OFF TIMER */

server.on("/offtimer",[]{

ac.setRaw(offTimer30);
ac.send();

timerStart=millis();
timerMinutes+=30;
timerType=1;

saveState();
sendPage();

});


/* ON TIMER */

server.on("/ontimer",[]{

ac.setRaw(onTimer30);
ac.send();

timerStart=millis();
timerMinutes+=30;
timerType=2;

saveState();
sendPage();

});


/* CLEAR TIMER */

server.on("/cleartimer",[]{

timerType=0;
timerMinutes=0;

applyState();

saveState();
sendPage();

});

server.begin();
}


/* ================== LOOP ================== */

void loop(){
server.handleClient();
}