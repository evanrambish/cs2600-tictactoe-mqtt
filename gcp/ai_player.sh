#!/bin/bash

MOVES=("A1" "B1" "C1" "A2" "B2" "C2" "A3" "B3" "C3")

echo "AI ready. It only plays in Mode:1 as O."

mosquitto_sub -h localhost -t tictactoe/status | while read -r msg
do
    echo "$msg"

    if [[ "$msg" == *"Mode:1"* && "$msg" == *"Turn:O"* ]]; then
        sleep 1
        move=${MOVES[$RANDOM % ${#MOVES[@]}]}
        echo "AI playing O:$move"
        mosquitto_pub -h localhost -t tictactoe/move -m "O:$move"
    fi
done