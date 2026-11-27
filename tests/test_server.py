import ctypes, tempfile, pathlib, http.client, socket, concurrent.futures, os, unittest
lib=ctypes.CDLL(os.environ.get('HD_TEST_LIBRARY','/tmp/libhdserver.so')); lib.HDStart.argtypes=[ctypes.c_char_p,ctypes.c_char_p,ctypes.c_ushort];lib.HDStart.restype=ctypes.c_void_p;lib.HDStop.argtypes=[ctypes.c_void_p]
class Test(unittest.TestCase):
 def setUp(self):
  self.tmp=tempfile.TemporaryDirectory();self.root=pathlib.Path(self.tmp.name)/'project';self.root.mkdir();(self.root/'index.html').write_text('<h1>OK</h1>');(self.root/'script.mjs').write_text('export const n=3;');(self.root/'data.json').write_text('{"ok":true}');(self.root/'space #%.txt').write_text('filename');(self.root/'audio.mp3').write_bytes(bytes(range(100)));(self.root/'sub').mkdir();(self.root/'sub'/'index.html').write_text('nested');(self.root.parent/'private.txt').write_text('private');(self.root/'escape.txt').symlink_to(self.root.parent/'private.txt');(self.root/'empty.txt').touch();
  with socket.socket() as s:s.bind(('127.0.0.1',0));self.port=s.getsockname()[1]
  self.handle=lib.HDStart(os.fsencode(self.root),None,self.port);self.assertTrue(self.handle)
 def tearDown(self):
  lib.HDStop(self.handle);self.tmp.cleanup()
 def req(self,path,method='GET',headers={}):
  c=http.client.HTTPConnection('127.0.0.1',self.port,timeout=5);c.request(method,path,headers=headers);r=c.getresponse();v=(r.status,dict(r.getheaders()),r.read());c.close();return v
 def test_index(self):self.assertEqual(self.req('/')[2],b'<h1>OK</h1>')
 def test_nested(self):self.assertEqual(self.req('/sub/')[2],b'nested')
 def test_module_mime(self):self.assertIn('javascript',self.req('/script.mjs')[1]['Content-Type'])
 def test_fetch(self):self.assertEqual(self.req('/data.json?x=1')[2],b'{"ok":true}')
 def test_encoded(self):self.assertEqual(self.req('/space%20%23%25.txt')[2],b'filename')
 def test_head(self):self.assertEqual(self.req('/audio.mp3','HEAD')[2],b'')
 def test_range(self):self.assertEqual(self.req('/audio.mp3',headers={'Range':'bytes=10-19'})[2],bytes(range(10,20)))
 def test_suffix(self):self.assertEqual(self.req('/audio.mp3',headers={'Range':'bytes=-10'})[2],bytes(range(90,100)))
 def test_invalid_range(self):self.assertEqual(self.req('/audio.mp3',headers={'Range':'bytes=1000-'})[0],416)
 def test_traversal(self):self.assertEqual(self.req('/%2e%2e/private.txt')[0],400)
 def test_symlink(self):self.assertEqual(self.req('/escape.txt')[0],403)
 def test_post(self):self.assertEqual(self.req('/','POST')[0],405)
 def test_wrong_host(self):self.assertEqual(self.req('/',headers={'Host':'evil.example'})[0],403)
 def test_cross_site(self):self.assertEqual(self.req('/',headers={'Sec-Fetch-Site':'cross-site'})[0],403)
 def test_cross_origin(self):self.assertEqual(self.req('/',headers={'Origin':'https://evil.example'})[0],403)
 def test_same_origin(self):self.assertEqual(self.req('/',headers={'Origin':f'http://127.0.0.1:{self.port}','Sec-Fetch-Site':'same-origin'})[0],200)
 def test_empty(self):self.assertEqual(self.req('/empty.txt')[2],b'')
 def test_missing(self):self.assertEqual(self.req('/missing')[0],404)
 def test_no_directory_listing(self):self.assertEqual(self.req('/sub')[0],404)
 def test_parallel(self):
  with concurrent.futures.ThreadPoolExecutor(max_workers=12) as ex:self.assertEqual(list(ex.map(lambda x:self.req('/script.mjs')[0],range(36))),[200]*36)
 def test_single_file(self):
  lib.HDStop(self.handle);self.handle=lib.HDStart(os.fsencode(self.root),b'index.html',self.port);self.assertTrue(self.handle);self.assertEqual(self.req('/index.html')[0],200);self.assertEqual(self.req('/data.json')[0],404)
if __name__=='__main__':unittest.main(verbosity=2)
