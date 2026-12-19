import importlib.util
import pathlib
import unittest
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("apply_shell_menu", ROOT/"console/ps4-shell-menu/tools/apply_menu.py")
menu = importlib.util.module_from_spec(spec)
spec.loader.exec_module(menu)

class ShellMenuTest(unittest.TestCase):
    def setUp(self):
        self.xml = '<system_settings version="1.0"><setting_list id="id_hen_settings">\n' + menu.XML_ANCHOR + ' title="Plugin Manager" />\n</setting_list></system_settings>'
        self.source = menu.INCLUDE_ANCHOR+'\nvoid hook() {\n'+menu.EVENT_ANCHOR+'\n OnPress_Original.ptr(p1, element, p3);\n}\n'
        self.make = "LIBS := -lSceRegMgr\nEXTRAFLAGS := -fvisibility=hidden"
    def test_own_entry_only(self):
        xml, source, make = menu.transform(self.xml,self.source,self.make)
        items = ET.fromstring(xml).find("setting_list")
        self.assertEqual([x.get("id") for x in items],["id_arcadia_network","id_plugin_manager"])
        self.assertIn('strcmp(Id, "id_arcadia_network") == 0',source)
        self.assertIn('g_PageID == wSID(L"id_hen_settings")',source)
        self.assertIn('Type->value.u32 == Button',source)
        self.assertEqual(source.count('arcadia_link_ps4(1)'),1)
        # Existing event stays delegated for every other menu item.
        self.assertIn("OnPress_Original.ptr(p1, element, p3)",source)
        self.assertIn("-lSceUserService",make)
        with self.assertRaises(ValueError):
            menu.transform(xml,source,make)
    def test_no_unknown_layout_or_multiple_anchors(self):
        for xml,source,make in [(self.xml.replace("id_plugin_manager","other"),self.source,self.make),
                                (self.xml,self.source+self.source,self.make),
                                (self.xml,self.source,"other")]:
            with self.assertRaises(ValueError):
                menu.transform(xml,source,make)

if __name__ == "__main__":
    unittest.main()
