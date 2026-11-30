#pragma once
// Relevé des commandes USB de la clé (option USB_TRACE), lu par tools/usbtrace.py.
#ifdef USB_TRACE
void startUsbTrace();
#else
inline void startUsbTrace() {}
#endif
