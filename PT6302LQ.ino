
//set your clock speed
#define F_CPU 8000000

#include <avr/io.h>
//#include <iom1284p.h>
#include <util/delay.h>
#include <avr/interrupt.h>

// Standard Input/Output functions 1284
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <util/atomic.h>
#include <stdbool.h>

volatile uint8_t portbhistory = 0xFF;     // default is high because the pull-up
  
volatile bool update = false;    // update = true;  // see the <lib stdbool.h>

#define FALSE 0
#define TRUE (!FALSE)

uint8_t now;
uint8_t last;
uint8_t number;

typedef uint8_t byte;

char tmp[14];
//char data[14];
int dataOverflows[14];

volatile uint8_t chr1;
volatile uint8_t chr2;

#define rst6302 PINC2

int testBit=0;
 char cntDebug=0;
unsigned int counter=0;
unsigned int triggerEvent=0;
unsigned int numberEvents=0;
unsigned int vectorOverflows[14];

unsigned char SegPins;
unsigned char Grid;

byte data[14];
byte dataIndex;

byte inData;
byte recData;

byte edge;
byte flagTF =0;  // flag to test true ou false

unsigned int overflows=0;
unsigned int overflowsLED=0;
unsigned int timer=0;

#define start_length 8
#define ONE_SIZE 4
#define ZERO_SIZE 1

#define BIT_IS_SET(byte, bit) (byte & (1 << bit))

#define BIT_IS_CLEAR(byte, bit) (!(byte & (1 << bit)))

#define VFD_in 8
#define VFD_clk 9
#define VFD_ce 10
#define VFD_rst 11


#define isLow() (!(PIND&~_BV(PIND2)))
  
  #define BIN(x) \
  ( ((0x##x##L & 0x00000001L) ? 0x01 : 0) \
  | ((0x##x##L & 0x00000010L) ? 0x02 : 0) \
  | ((0x##x##L & 0x00000100L) ? 0x04 : 0) \
  | ((0x##x##L & 0x00001000L) ? 0x08 : 0) \
  | ((0x##x##L & 0x00010000L) ? 0x10 : 0) \
  | ((0x##x##L & 0x00100000L) ? 0x20 : 0) \
  | ((0x##x##L & 0x01000000L) ? 0x40 : 0) \
  | ((0x##x##L & 0x10000000L) ? 0x80 : 0))

void ShowData();
void BuildArray();
void ShowArray();

/*************************************************************************/
/**************************** Start VFD Zone *****************************/
/*************************************************************************/
void pt6302_init(void){
  unsigned char i;

  _delay_ms(300); //power_up delay

  // set GPO pins to low
  
  cmd_with_stb(0b01000000); //
  _delay_us(60);
  
  // Configure VFD display (number of grids)
  
  cmd_with_stb(0b01100011); //(0b01100110); //14 grids  (0b01100111) //15 grids  //bin(00000001) 9grids
  _delay_us(60);
  

  // set DIMM/PWM to value
  
  cmd_with_stb((0b01010000) | 7); //(0b01010000) | 7); //0 min - 7 max  )(0b01010000)
  _delay_us(60);
  
  
  // switch off extra "ADRAM"
  
  cmd_with_stb(0b00110000); //
  for(i=0;i<12;i++)
  {
    cmd_with_stb(0x20);
  }
  _delay_us(60);
  
  // test mode: light all
  
  cmd_with_stb(0b01110011); //
  _delay_us(60);
  
  // normal mode

  cmd_with_stb(0b01110000); //((0b01110000); //test off-normal mode on  (0b01110000)
  _delay_us(60);
}
void cmd_without_stb(unsigned char a){
  // send without stb
  unsigned char data = 170; //value to transmit, binary 10101010
  unsigned char mask = 1; //our bitmask
  
  data=a;
  //This don't send the strobe signal, to be used in burst data send
   for (mask = 00000001; mask>0; mask <<= 1) { //iterate through bit mask
     digitalWrite(VFD_clk, LOW);
     if (data & mask){ // if bitwise AND resolves to true
        digitalWrite(VFD_in, HIGH);
     }
     else{ //if bitwise and resolves to false
       digitalWrite(VFD_in, LOW);
     }
    delayMicroseconds(5);
    digitalWrite(VFD_clk, HIGH);
    delayMicroseconds(5);
   }
}
void cmd_with_stb(unsigned char a){
  // send with stb
  unsigned char data = 170; //value to transmit, binary 10101010
  unsigned char mask = 1; //our bitmask
  
  data=a;
  
  //This send the strobe signal
  //Note: The first byte input at in after the STB go LOW is interpreted as a command!!!
  digitalWrite(VFD_ce, LOW);
  delayMicroseconds(1);
         for (mask = 00000001; mask>0; mask <<= 1) { //iterate through bit mask
           digitalWrite(VFD_clk, LOW);
           delayMicroseconds(1);
                   if (data & mask){ // if bitwise AND resolves to true
                      digitalWrite(VFD_in, HIGH);
                   }
                   else{ //if bitwise and resolves to false
                     digitalWrite(VFD_in, LOW);
                   }
          digitalWrite(VFD_clk, HIGH);
          delayMicroseconds(1);
         }
   digitalWrite(VFD_ce, HIGH);
   delayMicroseconds(1);
}
void test_VFD(void){
  /* 
  Here do a test for all segments of 5 grids
  each grid is controlled by a group of 2 bytes
  by these reason I'm send a burst of 2 bytes of
  data. The cycle for do a increment of 3 bytes on 
  the variable "i" on each test cycle of FOR.
  */
  // to test 6 grids is 6*3=18, the 8 gird result in 8*3=24.
 
  clear_VFD();
      
      digitalWrite(VFD_ce, LOW);
      delayMicroseconds(1);
      cmd_with_stb(0b00000001); // cmd 1 // 5 Grids & 16 Segments
      cmd_with_stb(0b01000000); // cmd 2 //Normal operation; Set pulse as 1/16
      
        digitalWrite(VFD_ce, LOW);
        delayMicroseconds(1);
        cmd_without_stb((0b11000000)); //cmd 3 wich define the start address (00H to 15H)
        
         for (int i = 0; i < 11 ; i++){ // test base to 16 segm and 5 grids
         cmd_without_stb(0b11111111); // Data to fill table 5*16 = 80 bits
         cmd_without_stb(0b11111111); // Data to fill table 5*16 = 80 bits
         cmd_without_stb(0b11111111); // Data to fill table 5*16 = 80 bits
         cmd_without_stb(0b11111111); // Data to fill table 5*16 = 80 bits
         }
    
      //cmd_without_stb(0b00000001); // cmd1 Here I define the 5 grids and 16 Segments
      //cmd_with_stb((0b10001000) | 7); //cmd 4
      digitalWrite(VFD_ce, HIGH);
      delay(1);
      delay(3000);  
}
void clear_VFD(void){
  /*
  Here I clean all registers 
  Could be done only on the number of grid
  to be more fast. The 12 * 3 bytes = 36 registers
  */
      for (int n=0; n < 11; n++){  // important be 10, if not, bright the half of wells./this on the VFD of 5 grids)
        cmd_with_stb(0b01100100); //       cmd 1 // 5 Grids & 16 Segments
        cmd_with_stb(0b01000000); //       cmd 2 //Normal operation; Set pulse as 1/16
        digitalWrite(VFD_ce, LOW);
        delayMicroseconds(1);
            cmd_without_stb((0b01100100) | n); // cmd 3 //wich define the start address (00H to 15H)
            cmd_without_stb(0b00000000); // Data to fill table of 5 grids * 16 segm = 80 bits on the table
            //
            //cmd_with_stb((0b10001000) | 7); //cmd 4
            digitalWrite(VFD_ce, HIGH);
            delayMicroseconds(100);
     }
}
void clear_VFD_ADRAM(void){
  // Only to clear the 2 additional bits of segments. See: (ADRAM DATA WRITE COMMAND ) pay attention to C0&C1
  /*
  Here I clean all registers 
  Could be done only on the number of grid
  to be more fast. The 12 * 3 bytes = 36 registers
  */
      for (int n=0; n < 11; n++){  // 
          digitalWrite(VFD_ce, LOW);
          delayMicroseconds(1);
            cmd_without_stb((0b00110000) | n); // cmd 3 //wich define the start address (00H to 15H)
            cmd_without_stb(0b00000000); // Data to fill table 16 grids 
            digitalWrite(VFD_ce, HIGH);
            delayMicroseconds(100);
      }
}
void send_data(unsigned char a){
  unsigned char data = 170; //value to transmit, binary 10101010
  unsigned char mask = 1; //our bitmask
  
  data=a;
  //This don't send the strobe signal, to be used in burst data send
  for (mask = 00000001; mask>0; mask <<= 1) { //iterate through bit mask
    PORTB &= ~(1 << VFD_clk);
    _delay_us(60);
    if (data & mask){ // if bitwise AND resolves to true
      PORTD |= (1 << VFD_in);
    }
    else{ //if bitwise and resolves to false
      PORTD &= ~(1 << VFD_in);
    }
    _delay_us(60);
    PORTB |= (1 << VFD_clk);
    _delay_us(60);
    //PORTB = (0 << VFD_clk);
    //_delay_us(60);
  }
  //PORTB |= (1 << VFD_clk);
}
void pt6302_print(unsigned char address, unsigned char *text){
  unsigned char c;
  digitalWrite(VFD_ce, LOW);
  cmd_without_stb((0b00010000) | (address & 0x0F)); //((0b00010000)) + (address & 0x0F) );//)(0b00010000
        while ( c = (*text++) )
        {
          cmd_without_stb(c); // & 0x7F); // 0x7F to 7bits ASCII code
        }
  digitalWrite(VFD_ce, HIGH);
  _delay_us(60);
}
void send_bits(unsigned char a){
  unsigned char mask = 1; //our bitmask
  unsigned char data;
  data=a;
  PORTB |= (1 << VFD_clk);
  _delay_us(60);
  for (mask = 0b00000001; mask>0; mask <<= 1) { //iterate through bit mask
    PORTB &= ~(1 << VFD_clk);
    _delay_us(60);
          if (data & mask){ // if bitwise AND resolves to true
            PORTD |= (1 << VFD_in);
          }
          else{ //if bitwise and resolves to false
            PORTD &= ~(1 << VFD_in);
          }
          _delay_us(60);
          PORTB |= (1 << VFD_clk);
          _delay_us(60);
          }
  // PORTB |= (1 << VFD_clk);
  // _delay_us(10);
}
void pt6302_cls(void){
unsigned char i;
  // cls DCRAM
 digitalWrite(VFD_clk, LOW);
  cmd_without_stb(0b00010000);//
      for(i=0;i<16;i++)
      {
      cmd_without_stb(' '); // Send space to clear the tube. Zone of DCRAM...
      }
 _delay_us(60); 
 digitalWrite(VFD_clk, HIGH);
  //
  // cls Data Write
  _delay_us(60);
 digitalWrite(VFD_clk, LOW);
  cmd_without_stb(0b00110000);//
      for(i=0;i<16;i++) 
      { 
      cmd_without_stb(' ');
      }
 _delay_us(60);
 digitalWrite(VFD_clk, HIGH);
 _delay_us(60);
}
unsigned char DigitTo7SegEncoder( unsigned char digit, unsigned char common){
 unsigned char SegVal;
   
   switch(digit)
   {
     case 0:  if(common == 1) SegVal = 0b00111111;
     else     SegVal = ~0b00111111;
     break;
     case 1:  if(common == 1) SegVal = 0b00000110;
     else     SegVal = ~0b00000110;
     break;
     case 2:  if(common == 1) SegVal = 0b01011011;
     else     SegVal = ~0b01011011;
     break;
     case 3:  if(common == 1) SegVal = 0b01001111;
     else     SegVal = ~0b01001111;
     break;
     case 4:  if(common == 1) SegVal = 0b01100110;
     else     SegVal = ~0b01100110;
     break;
     case 5:  if(common == 1) SegVal = 0b01101101;
     else     SegVal = ~0b01101101;
     break;
     case 6:  if(common == 1) SegVal = 0b01111101;
     else     SegVal = ~0b01111101;
     break;
     case 7:  if(common == 1) SegVal = 0b00000111;
     else     SegVal = ~0b00000111;
     break;
     case 8:  if(common == 1) SegVal = 0b01111111;
     else     SegVal = ~0b01111111;
     break;
     case 9:  if(common == 1) SegVal = 0b01101111;
     else     SegVal = ~0b01101111;
   }
   return SegVal;
 } 
 void binaryToHex(const char *inStr, char *outStr) {
   // outStr must be at least strlen(inStr)/4 + 1 bytes.
   static char hex[] = "0123456789ABCDEF";
   int len = strlen(inStr) / 4;
   int i = strlen(inStr) % 4;
   char current = 0;
     if(i) { // handle not multiple of 4
             while(i--) {
               current = (current << 1) + (*inStr - '0');
               inStr++;
             }
       *outStr = hex[current];
       ++outStr;
     }
           while(len--) {
             current = 0;
             for(i = 0; i < 4; ++i) {
               current = (current << 1) + (*inStr - '0');
               inStr++;
             }
             *outStr = hex[current];
             ++outStr;
           }
   *outStr = 0; // null byte
 }
 void strrevert1(char *string){
   // Inverter the contents of pointer of string
   // and let it reverted until the next call of
   // function! exp: char letter[16] = "jogos.....tarde";
   // To do a declaration of pointer:  char* ptr=letter;
   // don't forget the null char "\0", this is a 1 more char
   // presente on the string.
   
   int len = 0;
   while (string[len])
   len++;

   int down = 0;
   int up = len - 1;

         while (up > down)
         {
           char c = string[down];
           string[down++] = string[up];
           string[up--] = c;
         }
 }
/*****************************************************************/
/************************ END VFD Zone ***************************/
/*****************************************************************/
void ShowData(){
pt6302_cls();
  //strcpy(tmp, "FEA5");
  //strrevert1(data);
  //itoa(overflows, tmp, 10);
  binaryToHex(data, tmp);
  //pt6302_cls();
  //strcpy(data, "RUNNING");
  //itoa(dataIndex, data, 10);
  pt6302_print(3, tmp);
  _delay_ms(500);
  timer=0;
  dataIndex = 0;
  triggerEvent=0;
  numberEvents=0;

}
void BuildArray(){
  dataOverflows[dataIndex]=overflows;
  overflows=0;
  dataIndex++;
}
void ShowArray(){ 
  for(int i=0; i<=dataIndex; i++)
  { 
    pt6302_cls();
    itoa(dataOverflows[i], tmp, 10);
    pt6302_print(3, tmp);
    _delay_ms(700);
  }
  
}

void setup() {
  // put your setup code here, to run once:
  // initialize digital pin LED_BUILTIN as an output.
    pinMode(LED_BUILTIN, OUTPUT);
  //pinMode(10, OUTPUT);
    Serial.begin(9600);
    /*CS12  CS11 CS10 DESCRIPTION
    0        0     0  Timer/Counter1 Disabled 
    0        0     1  No Prescaling
    0        1     0  Clock / 8
    0        1     1  Clock / 64
    1        0     0  Clock / 256
    1        0     1  Clock / 1024
    1        1     0  External clock source on T1 pin, Clock on Falling edge
    1        1     1  External clock source on T1 pin, Clock on rising edge
  */
    
  //Set PORT
  DDRD = 0xFF;  // IMPORTANT: from pin 0 to 7 is port D, from pin 8 to 13 is port B
  PORTD=0x00;
  DDRB =0xFF;
  PORTB =0x00;

  digitalWrite(VFD_rst, HIGH);
  pt6302_init();

}
void loop(){ 
  cmd_with_stb(0b01010111);  // set light
  delay(10);
  cmd_with_stb(0b01110011); //All on
  delay(5000);
  cmd_with_stb(0b01110001); //All off
  delay(500); 
  cmd_with_stb(0b01110011); //All on
  delay(5000);
  cmd_with_stb(0b01110001); //All off
  delay(500);
  cmd_with_stb(0b01110000); //Normal display
  
       while(1){
         //
          cmd_with_stb(0b01000011); //Set P1 & P2 on
          delay(300);
          cmd_with_stb(0b01000000); ////Set P1 & P2 off
          delay(300);
          cmd_with_stb(0b01000011); //Set P1 & P2 on
          delay(300);
          cmd_with_stb(0b01000000); ////Set P1 & P2 off
          delay(300);
          cmd_with_stb(0b01000011); //Set P1 & P2 on
          delay(300);
          cmd_with_stb(0b01000000); ////Set P1 & P2 off
          delay(300);
          
  pt6302_cls();
  clear_VFD_ADRAM(); // Only to clear the 2 additional bits of segments. See: (ADRAM DATA WRITE COMMAND ) pay attention to C0&C1
  //HCD-BX20i, HCD-BX30R, and HCD-BX50BTi
          strcpy(data, "           ");
          strrevert1(data);
          pt6302_print(0,data);
          strcpy(data, " HI FOLKS  ");
          strrevert1(data);
          pt6302_print(0,data);
          delay(2000);
          strcpy(data, "   SONY    ");
          strrevert1(data);
          pt6302_print(0,data);
          delay(2000);
          strcpy(data, " HCD-BX20i ");
          strrevert1(data);
          pt6302_print(0,data);
          delay(2000);
          strcpy(data, "           ");
          strrevert1(data);
          pt6302_print(0,data);
          delay(500);
          strcpy(data, " PT6302LQ  ");
          strrevert1(data);
          pt6302_print(1,data);
          delay(2000);
          clear_VFD();
       }
}
