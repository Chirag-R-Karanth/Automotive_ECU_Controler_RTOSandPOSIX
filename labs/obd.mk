build/obd: labs/obd.c labs/trace.h
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@
.PHONY: check-obd
check-obd: build/obd
	echo '0,100,800,90,1,NORMAL,30,0,1,0' | $< 010C | grep -Fx '0 41 0C 0C 80'
	echo '0,100,800,90,1,NORMAL,30,0,1,0' | $< 0149 | grep -Fx '0 41 49 FF'
	echo '0,100,800,90,0,SENSOR_FAULT,0,1,1,0' | $< 0105 | grep -Fx '0 NO DATA'
	printf '%s\n' '0,80,800,110,1,HOT,25,1,1,0' '20,80,800,95,0,SENSOR_FAULT,0,1,1,0' '40,80,800,95,1,NORMAL,80,1,1,0' | $< 03 | grep -Fx '40 43 02 02 17 01 15'
test: check-obd
