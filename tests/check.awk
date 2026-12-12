NR == 1 { next }
NF != 10 || $1 != (NR-2)*20 { bad = 1 }
$6 == "HOT" { hot++; if ($7 > 25 || !$8) bad = 1 }
$1 >= 3000 && $1 < 3580 { if ($6 != "SENSOR_FAULT" || $7 || !$8) bad = 1 }
$1 == 3580 && $6 != "NORMAL" { bad = 1 }
$1 == 4200 && (!$10 || $9 < 35) { bad = 1 }
END { if (bad || !hot || NR != 251) exit 1 }
