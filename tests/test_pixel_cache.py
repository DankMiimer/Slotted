import hashlib,io,json,struct,tempfile,unittest
from pathlib import Path
from PIL import Image
from PIL.PngImagePlugin import PngInfo
from tools.frontend.pixel_cache import build,MAGIC

class PixelCache(unittest.TestCase):
    def test_rgb_and_alpha_roundtrip_and_source_binding(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            for mode in ['RGB','RGBA']:
                source=root/(mode+'.png');output=root/(mode+'.sqoi')
                pixels=bytes((n*73)%256 for n in range(9*7*len(mode)));Image.frombytes(mode,(9,7),pixels).save(source)
                original=source.read_bytes();meta=build(source,output);packet=output.read_bytes()
                self.assertEqual(packet[:8],MAGIC);self.assertEqual(packet[8:40],hashlib.sha256(original).digest())
                self.assertEqual(packet[40:72],hashlib.sha256(packet[76:]).digest());self.assertEqual(struct.unpack('<I',packet[72:76])[0],len(packet)-76)
                with Image.open(io.BytesIO(packet[76:])) as decoded:self.assertEqual(decoded.tobytes(),pixels)
                self.assertEqual(meta['pixelSHA256'],hashlib.sha256(pixels).hexdigest());self.assertEqual(source.read_bytes(),original)
                with self.assertRaises(FileExistsError):build(source,output)
                with self.assertRaises(FileExistsError):build(source,source)
                self.assertEqual(json.loads(output.with_suffix('.sqoi.json').read_text())['sourceSHA256'],meta['sourceSHA256'])

    def test_unsupported_sources_are_preserved(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            for mode in ['P','L','I;16']:
                source=root/(mode.replace(';','-')+'.png');Image.new(mode,(8,8)).save(source);before=source.read_bytes()
                with self.assertRaises(ValueError):build(source,root/(mode+'.sqoi'))
                self.assertEqual(source.read_bytes(),before)
            source=root/'profiled.png';info=PngInfo();info.add(b'gAMA',struct.pack('>I',45455));Image.new('RGB',(2,2)).save(source,pnginfo=info)
            with self.assertRaises(ValueError):build(source,root/'profiled.sqoi')
            source=root/'transparent-rgb.png';Image.new('RGB',(2,2),(0,0,0)).save(source,transparency=(0,0,0));before=source.read_bytes()
            with self.assertRaises(ValueError):build(source,root/'transparent-rgb.sqoi')
            self.assertEqual(source.read_bytes(),before)
if __name__=='__main__':unittest.main()
