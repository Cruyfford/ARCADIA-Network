#!/usr/bin/env python3
"""Apply one opt-in menu item to a *separate*, pinned Scene-Collective checkout.

This operates on developer source files only. It does not write to a PS4,
alter Sony's menu files, build HEN, add hooks, or load any module.
"""
from pathlib import Path
import argparse
import hashlib
import shutil
import subprocess
import xml.etree.ElementTree as ET

UPSTREAM_REV = "49534177d69d17609bcc09cd185c88df42fed8b5"
ROOT = Path(__file__).resolve().parents[3]
ITEM_ID = "id_arcadia_network"
XML_ANCHOR = '    <link id="id_plugin_manager"'
XML_ITEM = ('    <button id="id_arcadia_network" title="ARCADIA Network" '
            'description="Open the installed independent ARCADIA Network application."/>\n')
INCLUDE_ANCHOR = '#include "settings_menu.h"'
EVENT_ANCHOR = '    final_printf("Id %s Value %s Type %d\\n", Id, Value, Type->value.u32);'
EVENT_INSERT = '''    // ARCADIA extension: only our own explicit button in the HEN settings page.
    // Never intercept the PSN page or unrelated menu events.
    if (Id && Type && Type->value.u32 == Button &&
        g_PageID == wSID(L"id_hen_settings") &&
        strcmp(Id, "id_arcadia_network") == 0)
    {
        ArcadiaLinkResult result = arcadia_link_ps4(1);
        OrbisNotificationRequest notification = {};
        notification.type = NotificationRequest;
        notification.targetId = -1;
        notification.useIconImageUri = 0;
        if (result.status == ARC_LINK_ACCEPTED)
            snprintf(notification.message, sizeof(notification.message),
                     "ARCADIA: launch requested. Confirm the application opens.");
        else
            snprintf(notification.message, sizeof(notification.message),
                     "ARCADIA: launch failed (stage %d, 0x%08X).",
                     (int)result.status, (unsigned)result.native_rc);
        sceKernelSendNotificationRequest(0, &notification, sizeof(notification), 0);
        final_printf("[ARCADIA] Menu launch status %d, 0x%08X\\n",
                     (int)result.status, (unsigned)result.native_rc);
        return;
    }
'''

def one(source: str, anchor: str) -> None:
    if source.count(anchor) != 1:
        raise ValueError(f"missing or ambiguous upstream anchor: {anchor[:75]}")

def transform(xml: str, settings: str, make: str) -> tuple[str, str, str]:
    if ITEM_ID in xml or ITEM_ID in settings:
        raise ValueError("ARCADIA entry already present")
    one(xml, XML_ANCHOR)
    one(settings, INCLUDE_ANCHOR)
    one(settings, EVENT_ANCHOR)
    one(make, "-lSceRegMgr")
    one(make, "EXTRAFLAGS := -fvisibility=hidden")
    original = ET.fromstring(xml)
    menu = original.find("./setting_list[@id='id_hen_settings']")
    if menu is None:
        raise ValueError("expected HEN settings page absent")
    patched_xml = xml.replace(XML_ANCHOR, XML_ITEM + XML_ANCHOR, 1)
    new_menu = ET.fromstring(patched_xml).find("./setting_list[@id='id_hen_settings']")
    if new_menu is None or new_menu.find(f"./button[@id='{ITEM_ID}']") is None:
        raise ValueError("ARCADIA entry is outside intended page")
    patched_settings = settings.replace(INCLUDE_ANCHOR, INCLUDE_ANCHOR+'\n#include "../link.h"',1)
    patched_settings = patched_settings.replace(EVENT_ANCHOR, EVENT_INSERT+EVENT_ANCHOR,1)
    patched_make = make.replace("-lSceRegMgr","-lSceRegMgr -lSceUserService",1)
    patched_make = patched_make.replace("EXTRAFLAGS := -fvisibility=hidden","EXTRAFLAGS := -DARCADIA_PS4 -fvisibility=hidden",1)
    return patched_xml, patched_settings, patched_make

def check_revision(checkout: Path) -> None:
    head = subprocess.check_output(["git","-C",str(checkout),"rev-parse","HEAD"],text=True).strip()
    if head != UPSTREAM_REV:
        raise ValueError("Unverified upstream revision; refusing to modify checkout")
    if subprocess.check_output(["git","-C",str(checkout),"status","--porcelain"],text=True).strip():
        raise ValueError("Upstream checkout must be clean")

def apply(checkout: Path) -> None:
    check_revision(checkout)
    src = checkout / "plugin_mono/source"
    paths = [checkout/"plugin_mono/data/hen_settings.xml",src/"shellui_patch/settings_menu.c",checkout/"plugin_mono/Makefile"]
    resolved = transform(*(p.read_text() for p in paths))
    copies = [(ROOT/"console/ps4-link/src"/n,src/n) for n in ("link.h","link.c","link_ps4.c")]
    copies.append((ROOT/"console/ps4-plugin/src/compat.h",checkout/"ps4-plugin/src/compat.h"))
    for original,destination in copies:
        if not original.is_file() or destination.exists():
            raise ValueError("adapter source missing, or destination already exists")
    for path,new in zip(paths,resolved):
        path.write_text(new)
    for original,destination in copies:
        destination.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(original,destination)
    print("ARCADIA menu added to pinned HEN source; no PSN or kernel changes were made.")

if __name__ == "__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("checkout",type=Path)
    args=p.parse_args()
    apply(args.checkout.resolve())
