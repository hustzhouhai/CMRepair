#!/bin/bash

process_name_set=("CMRepairCoordinator" "CMRepairPeerNode")

for name in ${process_name_set[*]}
do
    ID=`ps -ef | grep "$name" | grep -v "$0" | grep -v "grep" | awk '{print $2}'`
    if [  -n  "$ID"  ];  then
        kill  -9  $ID;
    fi
done
