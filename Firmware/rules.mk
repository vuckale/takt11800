SRC += matrix.c
CUSTOM_MATRIX = lite
SRC += led_control.c

PS2_DRIVER = interrupt

SRC += trackball_startup.c
LDFLAGS += -Wl,--wrap=ps2_mouse_init
LDFLAGS += -Wl,--wrap=ps2_mouse_task
