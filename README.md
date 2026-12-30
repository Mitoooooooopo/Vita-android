# Vita-android

vita android is a project that uses androids 32bit userspace to run vita binaries near natievly on android cutting
some performence overhead  produced by cpu emulation

Not all games work compatiblity is very limited for now only 2 texture formats are handled and module loading support is still not available(for now)

it loads the vitas velf/decrypted self to androids memory and patch vita os function calls stub address using a asm trampoline to point at our  HLE implementaion

it uses vita3k shader compiler component to translate gxm shaders to glsl

https://github.com/Vita3K/Vita3K.git



## Vita Runner is small android app wrapper over Vita-android

# How to install

grab the release version from latest releases 

open the app click open vpk and choose your binary  

all logs and data are stored in apps internal directory


## Requirements

android 8.0+

Open Gl ES 3.2 support

32 bit mode some new android have dropped 32bit support it wont work without 32bit support

Max Vertex shader storage blocks and max fragement shader storage blocks should be atleast 1 or above



# # Thanks 

Xerpi,  project use a piece from his vita2hos project that connect vita3k shader compiler

Vita3k
this project uses vita3ks shader compiler component and portions of the project is build by looking at vita3k implementaion
consider supporting and donating to vita3k
https://vita3k.org/#donate

Thanks to Vita hombrew community and VitaSDK

# # Notice

PlayStation Vita is a trademark of Sony Interactive Entertainment.

project is not affiliated with sony its a fan project
