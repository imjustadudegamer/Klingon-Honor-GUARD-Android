package com.khg.android;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;

/**
 * Same-directory temp + fsync + rename over the live config, with a .bak
 * snapshot.  Pure Java so it can be exercised by a host-side fixture test.
 */
final class KhgAtomicFile {
    private KhgAtomicFile() {}

    static void write(File target, byte[] data) throws IOException {
        if (target == null) throw new IOException("null config target");
        File dir = target.getParentFile();
        if (dir != null && !dir.exists() && !dir.mkdirs())
            throw new IOException("could not create " + dir.getAbsolutePath());
        File tmp = new File(dir, target.getName() + ".tmp");
        File bak = new File(dir, target.getName() + ".bak");
        if (target.isFile()) {
            try {
                Files.copy(target.toPath(), bak.toPath(), StandardCopyOption.REPLACE_EXISTING);
            } catch (Exception ignored) {
                // Backup failure must not block the real write.
            }
        }
        FileOutputStream out = null;
        try {
            out = new FileOutputStream(tmp);
            out.write(data);
            out.flush();
            out.getFD().sync();
        } finally {
            if (out != null) out.close();
        }
        boolean moved = tmp.renameTo(target);
        if (!moved) {
            try {
                Files.move(tmp.toPath(), target.toPath(),
                        StandardCopyOption.REPLACE_EXISTING,
                        StandardCopyOption.ATOMIC_MOVE);
                moved = true;
            } catch (Exception first) {
                try {
                    Files.move(tmp.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
                    moved = true;
                } catch (IOException second) {
                    tmp.delete();
                    throw second;
                }
            }
        }
        if (!moved) {
            tmp.delete();
            throw new IOException("could not replace " + target.getAbsolutePath());
        }
    }
}
