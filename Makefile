MOD     := Miami
WIN_CXX := i686-w64-mingw32-g++
LIN_CXX := g++
WIN_SRC := $(wildcard src/windows/*.cpp)
LIN_SRC := $(wildcard src/linux/*.cpp)
BASE    := -Os -fno-builtin -fno-exceptions -fno-rtti -fno-ident -ffile-prefix-map="$(CURDIR)"=. -fdebug-prefix-map="$(CURDIR)"=. -s
WIN_FLG := $(BASE) -nostdlib -nodefaultlibs -shared -e _DllMain@12 -Wl,--no-insert-timestamp
WIN_LIB := -lkernel32
LIN_FLG := -m32 -fPIC -U_FORTIFY_SOURCE -fno-stack-protector $(BASE) -shared -nodefaultlibs -Wl,--strip-all,--hash-style=both
LIN_LIB := -Wl,--no-as-needed -l:libdl.so.2 -lc

.PHONY: win linux clean

win:
	mkdir -p release/windows
	$(WIN_CXX) $(WIN_FLG) $(WIN_SRC) $(WIN_LIB) -o release/windows/$(MOD).asi

linux:
	mkdir -p release/linux
	$(LIN_CXX) $(LIN_FLG) $(LIN_SRC) $(LIN_LIB) -o release/linux/$(MOD).so
	objcopy --remove-section=.comment release/linux/$(MOD).so

clean:
	rm -f release/windows/*.asi release/linux/*.so
