#!/bin/bash
DOMAIN=$1
i=$2

curl "$DOMAIN/authenticate" -d "{\"method\":\"logon\",\"secret\":\"boo$i\"}" -b "cookie$i" -c "cookie$i" -s > /dev/null

curl -b "cookie$i" -c "cookie$i" "$DOMAIN/my/num$i" -d $i

rm "cookie$i"
