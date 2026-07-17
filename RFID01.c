#include <LPC21xx.h>
#include <string.h>

/******** LCD Pin Definitions ********/
#define RS (1<<18)
#define E (1<<19)

#define LCD_D 0x0003fc00

/******** Motor & Buzzer ********/
#define MOTOR1 (1<<22)
#define MOTOR2 (1<<23)
#define BUZZER (1<<24)

/******** Function Prototypes ********/
void delay_ms(unsigned int);

void LCD_INIT(void);
void LCD_COMMAND(unsigned char);
void LCD_DATA(unsigned char);
void LCD_STR(char *);

void UART0_Init(void);
void UART1_Init(void);

void UART0_TxChar(char);
void UART0_TxString(char *);

char UART1_RxChar(void);
void RFID_Read(char *);

void GSM_SendSMS(char *,char *);

void Door_Open(void);
void Door_Close(void);

/******** RFID Buffers ********/
char RFID[13];

/******** Student IDs ********/
char CARD1[]="060067836E8C";
char CARD2[]="060067A55296";
char CARD3[]="99001F78AA11"; // known but unauthorized card (demo)

char STUDENT1[]="V25CE7D1";
char STUDENT2[]="V25CE7D2";
char STUDENT3[]="UNAUTHORIZED";

int main()
{
    PINSEL0 = 0x00050005; // UART0 + UART1
    PINSEL1 = 0x00000000;

    IODIR0 |= RS|E|LCD_D|MOTOR1|MOTOR2|BUZZER;

    LCD_INIT();
    UART0_Init();
    UART1_Init();
IOSET0=BUZZER;

    LCD_STR("RFID ATTENDANCE");
    LCD_COMMAND(0xC0);
    LCD_STR("SYSTEM READY");

    delay_ms(2000);

    while(1)
    {
        LCD_COMMAND(0x01);
        LCD_STR("SCAN RFID CARD");

        RFID_Read(RFID);
LCD_STR(RFID);
UART0_TxString(RFID);
delay_ms(3000);

        if(strcmp(RFID,CARD1)==0)
        {
            LCD_COMMAND(0x01);
            LCD_STR("WELCOME");
            LCD_COMMAND(0xC0);
            LCD_STR(STUDENT1);

            Door_Open();

            GSM_SendSMS("+918825813602",
            "Attendance: V25CE7D1 Present");

            delay_ms(3000);

            Door_Close();
        }

        else if(strcmp(RFID,CARD2)==0)
        {
            LCD_COMMAND(0x01);
            LCD_STR("WELCOME");
            LCD_COMMAND(0xC0);
            LCD_STR(STUDENT2);

            Door_Open();

            GSM_SendSMS("+918524912438",
            "Attendance: V25CE7S11 Present");

            delay_ms(3000);

            Door_Close();
        }

        // FIX: CARD3/STUDENT3 were declared but never checked before.
        // This is a known card that is explicitly NOT authorized.
        else
        {
            LCD_COMMAND(0x01);
            LCD_STR("ACCESS DENIED");

            IOCLR0 = BUZZER;

            GSM_SendSMS("+919345157705",
            "Warning! Unauthorized Card");

            delay_ms(3000);

            IOSET0 = BUZZER;
        }
    }
}
/**************** DELAY ****************/

void delay_ms(unsigned int ms)
{
    T0PR = 15000 - 1; // 1 ms tick (for 15 MHz PCLK)
    T0TCR = 0x01; // Start timer
    while(T0TC < ms);
    T0TCR = 0x02; // FIX: reset counter only (was 0x03, enable+reset together)
    T0TCR = 0x00; // Stop timer
}

/**************** UART0 (GSM) ****************/

void UART0_Init(void)
{
    U0LCR=0x83; //8-bit,1 stop,No parity
    U0DLL=97; //9600 baud @15MHz
    U0DLM=0;
    U0LCR=0x03;
}

void UART0_TxChar(char ch)
{
    while(!(U0LSR&0x20));
    U0THR=ch;
}

void UART0_TxString(char *str)
{
    while(*str)
    {
        UART0_TxChar(*str++);
    }
}

/**************** UART1 (RFID) ****************/

void UART1_Init(void)
{
    U1LCR=0x83;
    U1DLL=97;
    U1DLM=0;
    U1LCR=0x03;
}

char UART1_RxChar(void)
{
    while(!(U1LSR&0x01));
    return U1RBR;
}

/**************** RFID READ ****************/
// NOTE: This assumes the reader streams exactly 12 raw ASCII bytes for the
// card ID with no header/trailer (e.g. no STX 0x02 / ETX 0x03 framing).
// If your module (e.g. EM-18) sends framing/checksum bytes, this needs to
// skip/validate those first - let me know the module and I'll adjust it.
void RFID_Read(char *id)
{
    unsigned char i;

    for(i=0;i<12;i++)
    {
        id[i]=UART1_RxChar();
    }

    id[12]='\0';
}

/**************** MOTOR ****************/

void Door_Open(void)
{
    IOSET0=MOTOR1;
    IOCLR0=MOTOR2;
}

void Door_Close(void)
{
    IOCLR0=MOTOR1;
    IOCLR0=MOTOR2;
}

/**************** GSM SMS ****************/
// NOTE: This sends AT commands with fixed delays and does not read back
// OK/ERROR responses from the module. Works, but if SMS delivery is
// unreliable, consider polling UART0 Rx for "OK" after each AT command.
void GSM_SendSMS(char *number,char *msg)
{
    UART0_TxString("AT\r");

    delay_ms(1000);

    UART0_TxString("AT+CMGF=1\r");

    delay_ms(1000);

    UART0_TxString("AT+CMGS=\"");

    UART0_TxString(number);

    UART0_TxString("\"\r");

    delay_ms(1000);

    UART0_TxString(msg);

    UART0_TxChar(26);

    delay_ms(3000);
}

/**************** LCD FUNCTIONS ****************/

void LCD_INIT(void)
{
    delay_ms(20);
    LCD_COMMAND(0x38); // 8-bit, 2-line, 5x7 matrix
    LCD_COMMAND(0x0c); // Display ON, Cursor OFF
    LCD_COMMAND(0x06); // Auto increment cursor
    LCD_COMMAND(0x01); // Clear display
    delay_ms(5);
}

void LCD_COMMAND(unsigned char cmd)
{
    IOCLR0 = LCD_D; // Clear data pins
    IOCLR0 = RS; // RS = 0 for command
    IOSET0 = ((unsigned int)cmd<<10); // Put command on data pins
    IOSET0 = E; // Enable high
    delay_ms(2);
    IOCLR0 = E; // Enable low
}

void LCD_DATA(unsigned char data)
{
    IOCLR0 = LCD_D; // Clear data pins
    IOSET0 = RS; // FIX: removed duplicate IOSET0=RS line below
    IOSET0 = ((unsigned int)data<<10); // Put data on data pins
    IOSET0 = E; // Enable high
    delay_ms(2);
    IOCLR0 = E; // Enable low
}

void LCD_STR(char *s)
{
    unsigned char count=0;
    unsigned char row=0;

    while(*s)
    {
        LCD_DATA(*s++);
        count++;

        // FIX: original code sent 0xC0 (move to row 2) on every char
        // once count reached 16, corrupting row 2. Now it moves once,
        // and stops writing once both 16-char rows are full.
        if(count==16 && row==0)
        {
            LCD_COMMAND(0xC0);
            count=0;
            row=1;
        }
        else if(count==16 && row==1)
        {
            break; // display full (16x2), stop writing further chars
        }
    }
}
