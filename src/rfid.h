#pragma once

// Initialise the RC522 reader on the 8-pin I/O connector (SPI2/FSPI).
void rfidBegin();

// Poll the reader and queue tag lookups. Call frequently from loop().
void rfidLoop();
