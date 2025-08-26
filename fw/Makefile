EXE_NAME=paint_lamp
MAKE_BINARY=yes

TCHAIN = arm-none-eabi-
MCPU += -mcpu=cortex-m0plus -mthumb
CDIALECT = gnu99
OPT_LVL = 2
DBG_OPTS = -gdwarf-2 -ggdb -g

CFLAGS   += -fvisibility=hidden -funsafe-math-optimizations -fdata-sections -ffunction-sections -fno-move-loop-invariants
CFLAGS   += -fmessage-length=0 -fno-exceptions -fno-common -fno-builtin -ffreestanding
CFLAGS   += -fsingle-precision-constant
CFLAGS   += $(C_FULL_FLAGS)
CFLAGS   += -Werror

LDFLAGS  += -specs=nano.specs
LDFLAGS  += -Wl,--gc-sections
LDFLAGS  += -Wl,--print-memory-usage

EXT_LIBS +=c m nosys

PPDEFS += STM32G031xx USE_HAL_DRIVER
INCDIR += . display
INCDIR += base/Core/Inc
INCDIR += base/Drivers/STM32G0xx_HAL_Driver/Inc
INCDIR += base/Drivers/STM32G0xx_HAL_Driver/Inc/Legacy
INCDIR += base/Drivers/CMSIS/Device/ST/STM32G0xx/Include
INCDIR += base/Drivers/CMSIS/Include
INCDIR += common
SOURCES += $(call rwildcard, ., *.c *.S *.s)
LDSCRIPT += base/STM32G031F8Px_FLASH.ld

include common/core.mk

#####################
### FLASH & DEBUG ###
#####################

flash: $(BINARY)
	@openocd -d0 -f target/stm32g0.cfg -c "program $< 0x08000000 verify reset exit"

ds:
	@openocd -d0 -f target/stm32g0.cfg

debug:
	@set _NO_DEBUG_HEAP=1
	@echo "file $(EXECUTABLE)" > .gdbinit
	@echo "set auto-load safe-path /" >> .gdbinit
	@echo "set confirm off" >> .gdbinit
	@echo "target extended-remote :3333" >> .gdbinit
	@arm-none-eabi-gdb -q -x .gdbinit