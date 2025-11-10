#include <xc.h>
#include <stdint.h>
#include <stdlib.h>


#pragma config FOSC = INTRC_NOCLKOUT
#pragma config WDTE = OFF
#pragma config PWRTE = OFF
#pragma config MCLRE = ON
#pragma config CP = OFF
#pragma config CPD = OFF
#pragma config BOREN = OFF
#pragma config IESO = OFF
#pragma config FCMEN = OFF
#pragma config LVP = OFF

#define _XTAL_FREQ 4000000


#define ADXL345_DEVID          0x00
#define ADXL345_DATA_FORMAT    0x31
#define ADXL345_BW_RATE        0x2C
#define ADXL345_POWER_CTL      0x2D
#define ADXL345_DATAX0         0x32


uint8_t ADXL345_Read(uint8_t address);
void ADXL345_Write(uint8_t address, uint8_t data);
void ADXL345_ReadXYZ(int16_t *x, int16_t *y, int16_t *z);
void DisplayAcceleration(int16_t x, int16_t y, int16_t z);

uint8_t sensor_ok = 0;

void main(void) {
    // Inicialización
    OSCCON = 0x68;
    ANSEL = 0x00;
    ANSELH = 0x00;
    TRISD = 0x00;
    PORTD = 0x00;
    
    // Configurar SPI 
    TRISC3 = 0;
    TRISC4 = 1;
    TRISC5 = 0;
    TRISA5 = 0;
    RA5 = 1;
    SSPSTAT = 0xC0;
    SSPCON = 0x30;
    
    __delay_ms(100);
    
    // Secuencia de test
    PORTD = 0xFF; __delay_ms(300);
    PORTD = 0x00; __delay_ms(300);
    PORTD = 0xFF; __delay_ms(300);
    PORTD = 0x00;
    
    // Verificar comunicación
    uint8_t devid = ADXL345_Read(ADXL345_DEVID);
    
    if(devid == 0xE5) {
        sensor_ok = 1;
        PORTD = 0x01;  // RD0 = Sensor detectado
        __delay_ms(1000);
        
        // Inicialización mínima
        ADXL345_Write(ADXL345_DATA_FORMAT, 0x08);
        ADXL345_Write(ADXL345_POWER_CTL, 0x08);
        __delay_ms(10);
        
        PORTD = 0x03;  // RD0+RD1 = Inicializado
        __delay_ms(1000);
        
    } else {
        PORTD = devid;
        while(1);
    }
    
    // Bucle principal MEJORADO
    int16_t x, y, z;
    uint16_t counter = 0;
    
    while(1) {
        counter++;
        
        // Leer los 3 ejes
        ADXL345_ReadXYZ(&x, &y, &z);
        
        
        DisplayAcceleration(x, y, z);
        
        // Latido en RD7
        PORTDbits.RD7 = (counter % 20 < 10);
        
        __delay_ms(100);
    }
}

uint8_t ADXL345_Read(uint8_t address) {
    uint8_t data;
    
    RA5 = 0;
    __delay_us(10);
    
    SSPBUF = (address | 0x80);
    while(!SSPSTATbits.BF);
    
    SSPBUF = 0x00;
    while(!SSPSTATbits.BF);
    data = SSPBUF;
    
    RA5 = 1;
    __delay_us(10);
    
    return data;
}

void ADXL345_Write(uint8_t address, uint8_t data) {
    RA5 = 0;
    __delay_us(10);
    
    SSPBUF = (address & 0x3F);
    while(!SSPSTATbits.BF);
    
    SSPBUF = data;
    while(!SSPSTATbits.BF);
    
    RA5 = 1;
    __delay_us(10);
}

//  Lectura múltiple
void ADXL345_ReadXYZ(int16_t *x, int16_t *y, int16_t *z) {
    uint8_t data[6];
    
    RA5 = 0;
    __delay_us(10);
    
    
    SSPBUF = 0xC0 | ADXL345_DATAX0;  // Multi-byte read + dirección
    while(!SSPSTATbits.BF);
    
    // Leer el primer byte de respuesta**
    SSPBUF = 0x00;
    while(!SSPSTATbits.BF);
    data[0] = SSPBUF;  // X0
    
    // Leer los 5 bytes restantes
    for(uint8_t i = 1; i < 6; i++) {
        SSPBUF = 0x00;
        while(!SSPSTATbits.BF);
        data[i] = SSPBUF;
    }
    
    RA5 = 1;
    
    // Convertir a 16 bits (little endian)
    *x = (int16_t)((data[1] << 8) | data[0]);
    *y = (int16_t)((data[3] << 8) | data[2]);
    *z = (int16_t)((data[5] << 8) | data[4]);
}

void DisplayAcceleration(int16_t x, int16_t y, int16_t z) {
    uint8_t display = 0;
    
    // RD0: Sensor OK
    if(sensor_ok) display |= 0x01;
    
    
    // RD1:Movimiento en X
    if(abs(x) > 80) display |= 0x02;
    
    // RD2: Movimiento en Y  
    if(abs(y) > 80) display |= 0x04;
    
    // RD3: Gravedad en Z detectada
    if(z > 200 && z < 400) display |= 0x08;
    
    // RD4-RD6: Magnitud del movimiento (ajustado)
    int16_t magnitude = (abs(x) + abs(y) + abs(z)) / 120;
    if(magnitude > 7) magnitude = 7;
    display |= (magnitude << 4);
    
    // Aplicar display (preservar RD7)
    PORTD = (PORTD & 0x80) | display;
}