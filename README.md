# CS2600 MQTT Tic-Tac-Toe

## Overview
This project implements a Tic-Tac-Toe game using MQTT communication between multiple systems:

- GCP VM
- ESP32
- Bash AI script
- Laptop GUI
- DuckDNS

## Game Modes

### Mode 1 (Single Player)
- Laptop = Player X  
- Bash AI = Player O  
- ESP32 is inactive

### Mode 2 (Two Player)
- Laptop = Player X  
- ESP32 = Player O  

## MQTT Topics

- `tictactoe/control` → mode selection & reset  
- `tictactoe/move` → player moves  
- `tictactoe/status` → game state updates  

## Demo Video

Project 5 (Tic-Tac-Toe) Demo:  
https://www.youtube.com/watch?v=GCsdS3out-U

## How to Run

### On GCP VM
```bash
cd ~/tictactoe-mqtt
./tictactoe_server &
./ai_player.sh &