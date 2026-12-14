CXX = g++.exe
RES = content.res
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -static -s -mwindows
LIBS = -ld3d11 -ldxgi -ld3dcompiler_47 -ld2d1 -ldwrite -lwindowscodecs -lole32 -luuid -lgdi32 -lwinmm -lxinput9_1_0 -limm32
HEADERS = race.hpp render.hpp world.hpp ships.hpp hud.hpp audio.hpp

.PHONY: all clean
all: SkyRush.exe

SkyRush.exe: main.cpp $(HEADERS) $(RES)
	$(CXX) $(CXXFLAGS) main.cpp $(RES) -o SkyRush.exe $(LIBS)

$(RES): content.rc racing.hlsl art/sunset.png art/arctic.png art/sky.ico
	windres.exe -i content.rc -O coff -o $(RES)

clean:
	-$(RM) SkyRush.exe $(RES)
