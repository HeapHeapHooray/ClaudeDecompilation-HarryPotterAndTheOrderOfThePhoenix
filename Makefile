CXX = zig c++
TARGET = harry.potter.exe
SRC = harry-potter.cpp
# Target 32-bit Windows (x86) and use the Windows GUI subsystem
# Removed msvcr80 - we're implementing the CRT ourselves
CXXFLAGS = -target x86-windows -mwindows -lgdi32 -luser32 -lkernel32 -lwinmm -nostdlib

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $<

clean:
	rm -f $(TARGET) msvcr80.lib
