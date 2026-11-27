#pragma once
#if !__has_include(<UIKit/UIKit.h>)
#error HTML Deck must be built with Apple's iOS SDK. Do not use Linux ABI stubs.
#endif
#import <UIKit/UIKit.h>
#import <WebKit/WebKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <zlib.h>
