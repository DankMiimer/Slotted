// Optional room/startup diagnostics; inert without their SLOT_SCENE_* log settings (MIT).
#pragma once
#include <string>
// Sparse lifecycle timestamps and preparation ownership; diagnostic logs only.
void slotRoomLifecycle(const char*event);
// Game-return steps to <SLOT_SCENE_STREAMLOG>.return.tsv on the decode log's steady clock:
// nullptr starts a sequence when a game ends, each step records the time since the previous
// one, and the first room frame afterwards ends it. Inert without the log setting.
void slotReturnStep(const char*step);
// Window::init: the renderer's context is current again (after a game, the room starts its
// return uploads here).
void slotRoomRendererReady();
// ResourceManager::reloadAll: one reloaded item's type and time, to <SLOT_SCENE_STREAMLOG>.reload.tsv
// while a game return is traced (see slotReturnStep).
void slotReloadNote(const char*type,double ms);
struct SlotRoomStage {
    enum Kind{Input,Update,Home,Swap,Count};
    explicit SlotRoomStage(Kind kind);
    ~SlotRoomStage();
    SlotRoomStage(const SlotRoomStage&)=delete;
    SlotRoomStage&operator=(const SlotRoomStage&)=delete;
private:
    Kind kind;unsigned long long started;
};
// Logs a labelled section taking 10 ms or more to "<SLOT_SCENE_ROOMLOG>.probes.tsv".
struct SlotRoomProbe {
    explicit SlotRoomProbe(const char*label);
    ~SlotRoomProbe();
    SlotRoomProbe(const SlotRoomProbe&)=delete;
    SlotRoomProbe&operator=(const SlotRoomProbe&)=delete;
private:
    const char*label;unsigned long long started;
};
// Thread-safe startup spans to <SLOT_SCENE_STREAMLOG>.startup.tsv. No fences,
// filesystem probes or timing calls when diagnostics are disabled.
struct SlotStartupProbe {
    explicit SlotStartupProbe(const char*phase,const std::string&tag="");
    ~SlotStartupProbe();
    SlotStartupProbe(const SlotStartupProbe&)=delete;
    SlotStartupProbe&operator=(const SlotStartupProbe&)=delete;
private:
    const char*phase;std::string tag;unsigned long long started=0;double cpu=0;
};
