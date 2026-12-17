#include "metal_surface.h"
#include "local_config.h"
#include <QFileInfo>
#import <Cocoa/Cocoa.h>
#import <QuartzCore/CAMetalLayer.h>
quint64 macPhysicalMemoryBytes(){
    return NSProcessInfo.processInfo.physicalMemory;
}

// Either the settings worker or the viewport can be the first Vulkan client.
void configureMacVulkanDriver(){
    static const bool configured=[]{
        if(!qEnvironmentVariableIsEmpty("VK_DRIVER_FILES") ||
           !qEnvironmentVariableIsEmpty("VK_ICD_FILENAMES"))return true;
        const QString manifest=QString::fromUtf8(WORKBENCH_VULKAN_DRIVER);
        return !manifest.isEmpty() && QFileInfo::exists(manifest) &&
               qputenv("VK_DRIVER_FILES",manifest.toUtf8());
    }();
    Q_UNUSED(configured);
}

void *createMetalLayer(WId nativeView){
    NSView *view=reinterpret_cast<NSView *>(nativeView);auto *layer=[CAMetalLayer new];
    view.wantsLayer=YES;view.layer=layer;layer.delegate=(id<CALayerDelegate>)view;return layer;
}
void resizeMetalLayer(void *ptr,int width,int height,double scale){auto *layer=(CAMetalLayer *)ptr;layer.contentsScale=scale;layer.drawableSize=CGSizeMake(width,height);}
void releaseMetalLayer(void *ptr){auto *layer=(CAMetalLayer *)ptr;layer.delegate=nil;[layer release];}
