
#include <SoftwareSerial.h>
#include <si5351.h>
#include <JTEncode.h>
#include <rs_common.h>
#include <int.h>
#include <string.h>

#include "Wire.h"

SoftwareSerial gps(3, 2);  // RX, TX
char test_data[100];



//char Lat[] = "xxxx.xxxxxx";
//char Lon[] = "xxxxx.xxxxxxxx";
char time_str[12];
char tmp_str[15];
int msg_id = 0;
int loc_valid = 0;
int time_slot = 0;
float lon, lat, utc, alt_num;

char call[7] = "KE8TJE";
char loc_public[] = "xxxxxx"; 


//#define FT8 1
#define WSPR 1
//#define sim 0

//#define disable_encode 1 //comment to encode WSPR
#define GPS_PD1616 1  //PD1616 GPS - PCB v1.4X

#define adc_threshold 3.95  //5V max ADC: voltage devided Vcc/2
//#define alt_test 1

//#define calibrate
#define calibration_offset 118UL ;
#define calibration_freq_shift_up 1

//#define blind_WSPR 1 //test mode without GPS lock
//#define debug_low 1 -  //unconnent only when needed
//#define adc_enc 1
//#define alt_enc 1

char grid[10];  //global variable


void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println(F("KE8TJE WSPR testing - 20 m"));
  time_slot = 0; 

#ifdef WSPR
  Serial.println(F("mode\t: WSPR"));
#endif

#ifdef disable_encode
  Serial.println(F("HF Tx\t: disable - Testing "));
#else
  Serial.println(F("HF Tx\t:ENABLE"));
#endif

  delay(5000);
  gps.begin(9600);
  setup_WSPR();
  set_tx_buffer(27);   //update the location

  utc = 3489.00;  //random value till GPS lock, 0 would send a packet

#ifdef calibrate
  calibrate_tx();
  while(1);
#endif

#ifdef blind_WSPR
  Serial.println(F("Blind WSPR TX"));
  encode();             //Send WSPR
#endif

}

void loop() {


  // put your main code here, to run repeatedly:
  while (gps.available() > 0) {
    String gps_raw = gps.readStringUntil('\n');
#ifdef debug_low
    Serial.println(gps_raw);
#endif
    //sim packet  $GPGLL,3938.76279,N,07958.40013,W,175359.00,A,A*7E

#ifdef GPS_PD1616
    if (gps_raw.substring(0, 6) == "$GNGGA") {
#else
    if (gps_raw.substring(0, 6) == "$GPGLL") {
#endif

#ifdef debug_low
      if (sim == 1) {

#ifdef GPS_PD1616
        gps_raw = "$GNGGA,020722.000,3938.3269,N,07957.1170,W,1,05,2.76,340.9,M,-33.0,M,,*44";
#else
        gps_raw = "$GPGLL,3964.61834,N,07997.41000,W,175359.00,A,A*7E";
#endif
        //v4.2 test data
        //Serial.println(gps_raw);
      }
#endif
      Serial.println(gps_raw);
      gps_raw.toCharArray(test_data, 100);
      char *p = strtok(test_data, ",");
      update_GPS(p);
    }
  }
}


void update_GPS(char *p) {

#ifdef GPS_PD1616
  //GPS PD1616 used
  p = strtok(NULL, ",");  //time
  utc = atof(p);

  p = strtok(NULL, ",");  //lat - <2>
  lat = atof(p) / 100.00;
  lat = int(lat) + (lat - int(lat)) * 100 / 60;

  p = strtok(NULL, ",");  // lat_char - <3>
  //South not handeld

  p = strtok(NULL, ",");  //lng - <4>
  lon = atof(p) / 100.00;
  lon = int(lon) + (lon - int(lon)) * 100 / 60;  //fix for minutes


  p = strtok(NULL, ",");  //dir - <5>
  if (p[0] == 'W') {
    // change lon to negative;
    lon = -lon;
  }

  p = strtok(NULL, ",");  //state - <6>

  if (p[0] >= '1' & p[0] <= '4') {
    togrid(lat, lon);
    loc_valid = 1;
  } else {
    // disable time update
    //return;
  }
  p = strtok(NULL, ",");
  p = strtok(NULL, ",");
  p = strtok(NULL, ",");  //<9> alt
  alt_num = atof(p);


#endif

  int sec = long(utc) % 100;
  int min = long(utc) % 10000 - sec;

  Serial.print(F("UTC:"));
  Serial.print(min);
  Serial.print(F(","));
  Serial.println(sec);
  Serial.println(grid);

  

#ifdef WSPR
  // WSPR
  if (sec == 0 & (min % 200) == 0 & loc_valid) {
    gps.stopListening();
    
    // update call to trigger t3-msg
    if (time_slot>1) 
      sprintf(test_data,"<%s>",call);
    else
      strcpy(test_data,call);




    //overide send only first 6 grid
    //location update on TX data
    for (int i = 0; i < 6; i++) {
          loc_public[i] = grid[i];
        }

    Serial.print(F("[i] WSPR-20m :"));
    Serial.print(time_slot);
    Serial.print(loc_public);
    Serial.print(test_data); 
    Serial.println();

    set_tx_buffer(27);   //update the location and encode
    encode();             //Send WSPR     


    time_slot += 1;
#endif

    delay(100);            //delay to avoid extra triggers
    Serial.println(F("End WSPR"));

    if (time_slot==4) time_slot = 0; //reset msg type rotation

    gps.listen(); 

  }else{
    // non critical functions 
    // limit execution 0.75 s 
  }


}