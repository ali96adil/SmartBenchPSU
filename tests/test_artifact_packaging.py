import hashlib, json, sys, tempfile, unittest, zipfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"firmware"/"scripts"))
from package_dev_artifact import package_dev_artifact
class DevelopmentArtifactPackagingTests(unittest.TestCase):
 def test_package_has_development_notice_provenance_and_hashes(self):
  with tempfile.TemporaryDirectory() as directory:
   root=Path(directory); payload=b"synthetic app binary"; binary=root/"app.bin"; binary.write_bytes(payload)
   archive_path,checksum_path,manifest=package_dev_artifact(binary,root/"out","v5.5.6","abcdef0123456789","0123456789abcdef")
   self.assertEqual(manifest["source_commit"],"abcdef0123456789"); self.assertEqual(manifest["build_commit"],"0123456789abcdef"); self.assertFalse(manifest["flash_approved"]); self.assertEqual(manifest["application_binary"]["sha256"],hashlib.sha256(payload).hexdigest())
   with zipfile.ZipFile(archive_path) as archive:
    self.assertEqual(set(archive.namelist()),{"smartbenchpsu_firmware.bin","manifest.json","DEVELOPMENT-ONLY.txt"}); self.assertEqual(archive.read("smartbenchpsu_firmware.bin"),payload); self.assertFalse(json.loads(archive.read("manifest.json"))["flash_approved"]); self.assertIn(b"NOT FOR FLASHING",archive.read("DEVELOPMENT-ONLY.txt"))
   self.assertIn(hashlib.sha256(archive_path.read_bytes()).hexdigest(),checksum_path.read_text(encoding="ascii"))
 def test_rejects_empty_binary_and_malformed_commit(self):
  with tempfile.TemporaryDirectory() as directory:
   root=Path(directory); binary=root/"app.bin"; binary.write_bytes(b"")
   with self.assertRaises(ValueError): package_dev_artifact(binary,root/"out","v5.5.6","abcdef0")
   binary.write_bytes(b"payload")
   with self.assertRaises(ValueError): package_dev_artifact(binary,root/"out","v5.5.6","not-a-sha")
 def test_rejects_malformed_build_commit_and_control_character_version(self):
  with tempfile.TemporaryDirectory() as directory:
   root=Path(directory); binary=root/"app.bin"; binary.write_bytes(b"payload")
   with self.assertRaises(ValueError):
    package_dev_artifact(binary,root/"out","v5.5.6","abcdef0123456789","not-a-sha")
   with self.assertRaises(ValueError):
    package_dev_artifact(binary,root/"out","v5.5.6\\ninvalid","abcdef0123456789")
 def test_archive_and_checksum_are_deterministic(self):
  with tempfile.TemporaryDirectory() as directory:
   root=Path(directory); binary=root/"app.bin"; binary.write_bytes(b"same synthetic application")
   first=package_dev_artifact(binary,root/"first","v5.5.6","abcdef0123456789","0123456789abcdef")
   second=package_dev_artifact(binary,root/"second","v5.5.6","abcdef0123456789","0123456789abcdef")
   self.assertEqual(first[0].read_bytes(),second[0].read_bytes())
   self.assertEqual(first[1].read_text(encoding="ascii"),second[1].read_text(encoding="ascii"))
if __name__=="__main__": unittest.main()
