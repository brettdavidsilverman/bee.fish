#!/bin/bash
DOMAIN=$1
echo $DOMAIN


for i in {1..200} 
do
   ./stress-domain.sh "$DOMAIN" "$i" &
done;



echo Finished