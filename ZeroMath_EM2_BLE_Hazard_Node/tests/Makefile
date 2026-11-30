CC ?= gcc
CF = -std=c11 -Wall -Wextra -Werror -O1 -fsanitize=address,undefined -I stubs -I ../config -I ../firmware/drivers -I ../firmware/processing -I ../firmware/ble -I .
all: test
th: test_hazard.c ../firmware/processing/hazard_classifier.c ../firmware/ble/ble_codec.c
	$(CC) $(CF) $^ -o $@ -lm
tr: test_registers.c mock_i2c_bus.c ../firmware/drivers/mpu6050.c ../firmware/drivers/bmp280_comp.c ../firmware/drivers/bmp280.c ../firmware/drivers/sht31.c
	$(CC) $(CF) $^ -o $@
test: th tr
	./th && ./tr
clean:
	rm -f th tr
