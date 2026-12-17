#pragma once
#include <QtGui/qwindowdefs.h>
quint64 macPhysicalMemoryBytes();
void configureMacVulkanDriver();
void *createMetalLayer(WId view);
void resizeMetalLayer(void *layer,int width,int height,double scale);
void releaseMetalLayer(void *layer);
