# Host checks only. No Zephyr toolchain, BLE adapter or panel required.
PYTHON ?= python3
BUILD_DIR ?= .build/host
HOST_FLAGS = -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -Isrc
CODEC = src/xtek.c src/xtek.h src/ble_proto.h
GALLERY = src/gallery.c src/gallery.h src/ble_proto.h src/flash_port.h
EPD = src/epd_spectra6.c src/epd_spectra6.h src/ble_proto.h
FINDER = src/finder.c src/finder.h
APP = src/ost_app.c src/ost_app.h src/ble_proto.c $(CODEC) $(GALLERY) $(EPD) $(FINDER)
NRF = target/nrf52840
NRF_PORT = $(NRF)/port.c $(NRF)/port.h $(NRF)/host/fake_hal.c $(NRF)/host/fake_hal.h

.PHONY: test test-c test-gallery test-epd test-finder test-ble test-app test-nrf52840 test-python clean

test: test-c test-ble test-app test-python

test-c: $(BUILD_DIR)/test_xtek test-gallery test-epd test-finder test-nrf52840
	$(BUILD_DIR)/test_xtek

test-gallery: $(BUILD_DIR)/test_gallery
	cd $(BUILD_DIR) && ./test_gallery

test-epd: $(BUILD_DIR)/test_epd
	$(BUILD_DIR)/test_epd

test-finder: $(BUILD_DIR)/test_finder
	$(BUILD_DIR)/test_finder

test-ble: $(BUILD_DIR)/test_ble
	cd $(BUILD_DIR) && ./test_ble

test-app: $(BUILD_DIR)/test_app
	cd $(BUILD_DIR) && ./test_app

test-nrf52840: $(BUILD_DIR)/test_nrf52840
	$(BUILD_DIR)/test_nrf52840

test-python: $(BUILD_DIR)/xtek.so
	$(PYTHON) -B tests/compare_python.py $(BUILD_DIR)/xtek.so

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/test_xtek: tests/test_xtek.c $(CODEC) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(HOST_FLAGS) $(CFLAGS) tests/test_xtek.c src/xtek.c $(LDFLAGS) -o $@

$(BUILD_DIR)/test_gallery: tests/test_gallery.c $(GALLERY) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(HOST_FLAGS) $(CFLAGS) tests/test_gallery.c src/gallery.c $(LDFLAGS) -o $@

$(BUILD_DIR)/test_epd: tests/test_epd.c $(EPD) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(HOST_FLAGS) $(CFLAGS) tests/test_epd.c src/epd_spectra6.c $(LDFLAGS) -o $@

$(BUILD_DIR)/test_finder: tests/test_finder.c $(FINDER) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(HOST_FLAGS) $(CFLAGS) tests/test_finder.c src/finder.c $(LDFLAGS) -o $@

$(BUILD_DIR)/xte_vectors.h: tests/xte_vectors.py ../tools/xte_protocol.py | $(BUILD_DIR)
	$(PYTHON) -B $< > $@.tmp
	mv $@.tmp $@

$(BUILD_DIR)/test_ble: tests/test_ble.c $(BUILD_DIR)/xte_vectors.h src/ble_proto.c $(CODEC) $(GALLERY) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(HOST_FLAGS) $(CFLAGS) -I$(BUILD_DIR) tests/test_ble.c src/ble_proto.c src/xtek.c src/gallery.c $(LDFLAGS) -o $@

$(BUILD_DIR)/test_app: tests/test_app.c $(BUILD_DIR)/xte_vectors.h $(APP) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(HOST_FLAGS) $(CFLAGS) -I$(BUILD_DIR) $(filter %.c,$^) $(LDFLAGS) -o $@

$(BUILD_DIR)/test_nrf52840: $(NRF)/host/test_port.c $(NRF_PORT) $(APP) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(HOST_FLAGS) $(CFLAGS) -I$(NRF) -DOST_FAKE_HAL -DOST_FLASH_ONLY $(filter %.c,$^) $(LDFLAGS) -o $@

$(BUILD_DIR)/xtek.so: $(CODEC) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(HOST_FLAGS) $(CFLAGS) -fPIC -shared src/xtek.c $(LDFLAGS) -o $@

clean:
	$(RM) $(BUILD_DIR)/test_nrf52840
	$(RM) $(BUILD_DIR)/test_app $(BUILD_DIR)/test_finder $(BUILD_DIR)/test_epd
	$(RM) $(BUILD_DIR)/test_xtek $(BUILD_DIR)/test_gallery $(BUILD_DIR)/xtek.so
	$(RM) $(BUILD_DIR)/test_ble $(BUILD_DIR)/xte_vectors.h $(BUILD_DIR)/xte_vectors.h.tmp
