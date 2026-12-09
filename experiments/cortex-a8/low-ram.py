#!/usr/bin/env python3
"""Apply a small, version-specific low-RAM policy to a verified release tree."""
from pathlib import Path
import difflib
import sys

source=Path(sys.argv[1])
path=Path("Source/WebKit/UIProcess/WebProcessPool.cpp")
p=source/path
old=p.read_text()
include='#include "config.h"'
function="void WebProcessPool::prewarmProcess(WebsiteDataStore* websiteDataStore)\n{"
assert old.count(include)==1 and old.count(function)==1
new=old.replace(include,include+"\n#include <wtf/RAMSize.h>",1)
new=new.replace(function,function+"""
#if PLATFORM(GTK)
    // On a 256 MiB reader do not reserve a process for speculative navigation.
    // Real navigation, process swapping, site isolation and sandbox are unchanged.
    if (WTF::ramSize() <= 320ULL * 1024 * 1024)
        return;
#endif
""".rstrip(),1)
p.write_text(new)
sys.stdout.writelines(difflib.unified_diff(old.splitlines(True),new.splitlines(True),
    fromfile="a/"+str(path),tofile="b/"+str(path)))


# The GTK coordinated compositor has a single pending-update state machine.
# Delay the timer instead of altering JS clocks, CSS, input or EPD waveform.
# Keep the normal zero-delay path unless explicitly requested in a lab.
path=Path("Source/WebKit/WebProcess/WebPage/CoordinatedGraphics/CompositingRunLoop.cpp")
p=source/path
old=p.read_text()
anchor="namespace WebKit {"
timer="m_updateTimer.startOneShot(0_s);"
assert old.count(anchor)==1 and old.count(timer)==3
new=old.replace('#include "CompositingRunLoop.h"', '#include "CompositingRunLoop.h"\n#include <cstdlib>\n#include <cstring>',1)
new=new.replace(anchor,anchor+"""
// Optional experimental coalescing; does not change rAF/JavaScript clocks.
static Seconds kaarneCompositorDelay()
{
#if PLATFORM(GTK)
    static const auto delay = [] {
        const char* mode = std::getenv("KAARNE_WEB_COMPOSITOR_RATE");
        if (mode && !std::strcmp(mode, "10"))
            return 100_ms;
        if (mode && !std::strcmp(mode, "5"))
            return 200_ms;
        return 0_ms;
    }();
    return delay;
#else
    return 0_ms;
#endif
}
""",1)
new=new.replace(timer,"m_updateTimer.startOneShot(kaarneCompositorDelay());")
p.write_text(new)
sys.stdout.writelines(difflib.unified_diff(old.splitlines(True),new.splitlines(True),
    fromfile="a/"+str(path),tofile="b/"+str(path)))
