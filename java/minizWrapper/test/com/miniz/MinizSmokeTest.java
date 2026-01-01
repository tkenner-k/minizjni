package com.miniz;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import java.nio.file.Files;
import java.nio.file.Path;

import static org.junit.jupiter.api.Assertions.*;

class MinizSmokeTest {

    @TempDir Path tmp;

    @Test
    void roundTripFile() throws Exception {
        Path input = tmp.resolve("input.bin");
        byte[] data = new byte[256 * 1024];
        for (int i = 0; i < data.length; i++) data[i] = (byte) (i * 31);
        Files.write(input, data);

        Path zip = tmp.resolve("one.zip");
        assertTrue(Miniz.compressFile(input.toString(), zip.toString(), 6));

        Path out = tmp.resolve("out.bin");
        assertTrue(Miniz.decompressFile(zip.toString(), out.toString()));

        assertArrayEquals(Files.readAllBytes(input), Files.readAllBytes(out));
    }

    @Test
    void roundTripDirectory() throws Exception {
        Path dir = tmp.resolve("dir");
        Files.createDirectories(dir.resolve("sub"));
        Files.writeString(dir.resolve("a.txt"), "hello");
        Files.writeString(dir.resolve("sub/b.txt"), "world");

        Path zip = tmp.resolve("dir.zip");
        assertTrue(Miniz.compressDirectory(dir.toString(), zip.toString(), 6));

        Path outDir = tmp.resolve("unzipped");
        assertTrue(Miniz.decompressDirectory(zip.toString(), outDir.toString()));

        assertEquals("hello", Files.readString(outDir.resolve("a.txt")));
        assertEquals("world", Files.readString(outDir.resolve("sub/b.txt")));
    }

    @Test
    void returnsFalseOnMissingSource() throws Exception {
        Path zip = tmp.resolve("missing.zip");
        assertFalse(Miniz.decompressFile(zip.toString(), tmp.resolve("x").toString()));
    }
}
