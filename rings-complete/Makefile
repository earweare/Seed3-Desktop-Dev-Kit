TARGET = Rings-Complete-0.3.0
DEBUG = 0
USE_FATFS = 1
OPT = -O3
APP_TYPE = BOOT_SRAM
LIBDAISY_DIR ?= ../libDaisy
EURORACK ?= ../eurorack
CPP_SOURCES = main.cpp $(wildcard vendor_cpp/*.cpp)
C_INCLUDES += -I$(EURORACK) -I$(LIBDAISY_DIR)/src
SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core
BOOT_BIN = $(SYSTEM_FILES_DIR)/dsy_bootloader_v6_4-extdfu-2000ms.bin
include $(SYSTEM_FILES_DIR)/Makefile
