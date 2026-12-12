build/dashboard: labs/dashboard.c labs/trace.h
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@
.PHONY: dashboard check-dashboard
dashboard: ecu build/dashboard
	ECU_LIVE=1 ./ecu demo 2>build/summary.log | build/dashboard
check-dashboard: build/dashboard
	echo '0,100,800,90,0,SENSOR_FAULT,0,1,35,1' | $< | grep -F 'Misses 1/1'
test: check-dashboard
