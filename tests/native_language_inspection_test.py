#!/usr/bin/env python3
import importlib.util
from pathlib import Path
import struct
import tempfile
import unittest
import sys
sys.dont_write_bytecode = True
spec = importlib.util.spec_from_file_location('inspect_native', Path(__file__).resolve().parents[1] / 'scripts/Inspect-NativeLanguage.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


def fixture(rows):
    entries = b''
    payload = b''
    for key, text in rows:
        data = text.encode('utf-16-be')
        entries += struct.pack('>IIH', key, len(payload)//2, len(data)//2)
        payload += data + b'\0\0'
    return struct.pack('>III', len(rows), 12+len(entries)+len(payload), len(payload)//2)+entries+payload


class InspectionTest(unittest.TestCase):
    def test_three_languages(self):
        for name in ('Earthworks Facility (Small)', 'Kleiner Earthworks-Betriebshof', 'Малая база Earthworks'):
            with self.subTest(name=name):
                self.assertEqual(module.btf_entries(fixture([(6160, name)])), {6160:name})
    def test_utf16_units(self):
        self.assertEqual(module.btf_entries(fixture([(1, 'A𐐷Б'), (5, '')])), {1:'A𐐷Б',5:''})
    def test_unsorted_ids(self):
        self.assertEqual(module.summarize(fixture([(580231,'x'),(300,'y')]))['max_id'],580231)
    def test_empty_table(self):
        self.assertIsNone(module.summarize(fixture([]))['max_id'])
    def test_duplicate(self):
        with self.assertRaises(ValueError): module.btf_entries(fixture([(1,'x'),(1,'y')]))
    def test_truncated(self):
        with self.assertRaises(ValueError): module.btf_entries(fixture([(1,'x')])[:-1])
    def test_invalid_span(self):
        data = bytearray(fixture([(1,'x')]))
        struct.pack_into('>I',data,16,20)
        with self.assertRaises(ValueError): module.btf_entries(data)
    def test_invalid_terminator(self):
        data = bytearray(fixture([(1,'x')]))
        data[-1]=1
        with self.assertRaises(ValueError): module.btf_entries(data)
    def test_embedded_terminator(self):
        with self.assertRaises(ValueError): module.btf_entries(fixture([(1,'x\0y')]))
    def test_read_only(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp); media=root/'media_soviet'; media.mkdir()
            p=media/'sovietEnglish.btf'; content=fixture([(3,'x')]); p.write_bytes(content)
            before={x.relative_to(root):x.read_bytes() for x in root.rglob('*') if x.is_file()}
            output=module.inspect(root)
            self.assertEqual(output['files']['sovietEnglish.btf']['count'],1)
            self.assertEqual(output['files']['SOVIET64.exe']['status'],'missing')
            self.assertEqual(output['files']['sovietRussian.btf']['status'],'missing')
            self.assertEqual(before,{x.relative_to(root):x.read_bytes() for x in root.rglob('*') if x.is_file()})

if __name__=='__main__': unittest.main(verbosity=2)
