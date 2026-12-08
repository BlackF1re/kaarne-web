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
