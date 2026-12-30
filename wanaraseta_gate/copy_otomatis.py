"""Copy the built firmware.bin into the active src_dir, the path OTA downloads."""
import os
import shutil

Import("env")


def copy_bin(source, target, env):
    dest = os.path.join(env.subst("$PROJECT_SRC_DIR"), "firmware.bin")
    shutil.copyfile(str(target[0].get_abspath()), dest)
    print(f"[OK] Firmware copied to {dest}")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", copy_bin)
