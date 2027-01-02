"""Exercise the embedded Ubuntu updater in an isolated directory without network."""
import hashlib
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

installer=Path(__file__).resolve().parents[2]/'rooms/relay/ubuntu/updates.sh'
source=installer.read_text().split("<<'PYTHON'\n",1)[1].split('\nPYTHON\n',1)[0]


class ReleaseCache(unittest.TestCase):
    def setUp(self):
        folder=tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.addCleanup(os.chdir,Path.cwd())
        os.chdir(folder.name)
        self.module={'__name__':'test'}
        exec(source,self.module)
        self.files={'arm64.apk':b'Android','setup.exe':b'Windows'}
        self.tag='v3.9.6'
        self.draft=False
        self.module['get']=self.fetch

    def fetch(self,url,limit):
        if url.endswith('/latest'):
            return json.dumps(dict(tag_name=self.tag,draft=self.draft,prerelease=False)).encode()
        base='gouzu-'+self.tag+'-'
        if url.endswith('SHA256SUMS.txt'):
            return ''.join(hashlib.sha256(body).hexdigest()+'  '+base+key+'\n'
                           for key,body in self.files.items()).encode()
        suffix=url.split(base)[1]
        return self.files[suffix]

    def test_both_files_required(self):
        self.tag='v3.9.1'
        self.module['refresh']()
        self.tag='v3.9.6'
        self.module['get']=lambda url,lim:b'partial' if url.endswith('.exe') else self.fetch(url,lim)
        with self.assertRaises(ValueError):
            self.module['refresh']()
        self.assertEqual(json.loads(Path('latest').read_text())['tag_name'],'v3.9.1')
        self.module['get']=self.fetch
        self.module['refresh']()
        for suffix,data in self.files.items():
            self.assertEqual(Path('packages-v3.9.6/builds/v3.9.6/gouzu-v3.9.6-'+suffix).read_bytes(),data)
        self.assertEqual(json.loads(Path('latest').read_text())['tag_name'],self.tag)
        with patch.dict(self.module,{'get':lambda url,lim:self.fetch(url,lim) if url.endswith('/latest') else self.fail('redownload')}):
            self.module['refresh']()

    def test_bad_tag_and_draft(self):
        for self.tag in ('v3.9.6-rc','v4.0/../file','v5.1\n'):
            with self.assertRaises(ValueError):
                self.module['refresh']()
        self.tag='v4.0'
        self.draft=True
        with self.assertRaises(ValueError):
            self.module['refresh']()
        self.assertFalse(Path('latest').exists())


if __name__=='__main__':
    unittest.main()
