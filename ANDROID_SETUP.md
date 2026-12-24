# Changes needed in your existing code

1. Build files: nothing to change. makefile.sdl2 stays for Termux, and
   android/app/src/main/cpp/CMakeLists.txt lists the same sources.
   Still missing: the vita3k-shader library.

2. The file with main() (elf.c?): rename main under Android, keeping the (int argc, char **argv) form.

       #ifdef __ANDROID__
       int run_vita(int argc, char **argv)
       #else
       int main(int argc, char **argv)
       #endif

3. io.c: add #include <limits.h> for PATH_MAX.

4. display.c: on Android, start the guest on a NEW thread, then call
   sdl_main_loop() directly on the current thread. Request an ES 3.2 context
   before creating the window.

5. Optional, so updates install over old APKs:

       keytool -genkeypair -keystore android/debug.keystore -storepass android \
         -keypass android -alias androiddebugkey -keyalg RSA -validity 10000 \
         -dname "CN=Debug"
