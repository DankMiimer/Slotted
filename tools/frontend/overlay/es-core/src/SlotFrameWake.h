// UI-thread pacing plus safe producer notification; no SDL dependency here (MIT).
#pragma once
void slotFrameWake();
void slotFramePostedWork();
int slotFrameGuiDelta(int elapsed);
