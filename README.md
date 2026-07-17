# Smart Attendance System using RFID and GSM

## Overview

This project is an RFID-based Smart Attendance System developed using the **LPC2148 ARM7 microcontroller** in Embedded C. The system reads RFID card IDs through UART, verifies them with stored IDs, displays the attendance status on a 16×2 LCD, sends SMS notifications using a GSM module, and controls a door motor for authorized users. Unauthorized cards trigger a buzzer and an alert SMS.

## Features

* LPC2148 (ARM7) microcontroller
* RFID authentication using UART1
* GSM SMS notification using UART0
* 16×2 LCD status display
* DC motor-based door control
* Buzzer alert for unauthorized access
* Modular Embedded C implementation

## Hardware

LPC2148, RFID Reader, GSM Module (SIM800/SIM900), 16×2 LCD, DC Motor, Motor Driver, Buzzer, RFID Tags.

## Software

Embedded C, Keil µVision, Flash Magic.
