#pragma once

// Initialise the onboard I2S speaker amplifier and playback task.
void audioBegin();

// Play the short confirmation chime asynchronously (non-blocking).
void audioPlaySuccess();
