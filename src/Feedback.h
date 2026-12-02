#pragma once

// Small, dependency-free feedback layer. Windows aliases are asynchronous,
// so they never stall the simulation; other platforms simply keep the visual
// feedback and remain silent until a real audio backend is added.
#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <mmsystem.h>
#endif

namespace warva::feedback {
inline void success() {
#ifdef _WIN32
    PlaySoundW(L"SystemAsterisk", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
#endif
}
inline void warning() {
#ifdef _WIN32
    PlaySoundW(L"SystemExclamation", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
#endif
}
inline void orderReady() {
#ifdef _WIN32
    PlaySoundW(L"SystemQuestion", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
#endif
}
}
