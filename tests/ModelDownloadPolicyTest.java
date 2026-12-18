package com.thinkoff.tensorfold;

import java.io.IOException;

public final class ModelDownloadPolicyTest {
    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
    private static void rejected(String current, String location) throws Exception {
        try {
            ModelDownloadPolicy.resolveHttpsRedirect(current, location);
            throw new AssertionError("unsafe redirect accepted: " + location);
        } catch (IOException expected) {}
    }
    public static void main(String[] args) throws Exception {
        check(ModelDownloadPolicy.validContentRange("bytes 1048576-2097151/4194304", 1048576, 4194304),
                "matching partial response");
        check(ModelDownloadPolicy.validContentRange("BYTES 2097152-4194303/4194304", 2097152, 4194304),
                "case-insensitive unit");
        check(!ModelDownloadPolicy.validContentRange(null, 1024, 4096), "missing header");
        check(!ModelDownloadPolicy.validContentRange("bytes 0-1023/4096", 1024, 4096), "wrong start");
        check(!ModelDownloadPolicy.validContentRange("bytes 1024-2047/8192", 1024, 4096), "wrong total");
        check(!ModelDownloadPolicy.validContentRange("bytes 1024-4096/4096", 1024, 4096), "end outside total");
        check(!ModelDownloadPolicy.validContentRange("bytes x-y/z", 1024, 4096), "malformed range");
        check(!ModelDownloadPolicy.validContentRange("bytes 1024-2047/*", 1024, 4096), "unknown total");
        check(!ModelDownloadPolicy.validContentRange("bytes 1024-2047/4096", 0, 4096), "zero offset");
        check(!ModelDownloadPolicy.validContentRange("bytes 2048-1024/4096", 2048, 4096), "end before start");
        check(!ModelDownloadPolicy.validContentRange("bytes 1024-2047/4096 trailing", 1024, 4096), "trailing junk");
        check(!ModelDownloadPolicy.validContentRange("bytes 999999999999999999999-999999999999999999999/4096", 1024, 4096),
                "numeric overflow");
        check(!ModelDownloadPolicy.validContentRange("bytes 1024-2047/4096", 1024, 1024), "expected size not greater than offset");

        check(ModelDownloadPolicy.resolveHttpsRedirect("https://huggingface.co/a", "https://cdn-lfs.huggingface.co/b")
                .getHost().equals("cdn-lfs.huggingface.co"), "HTTPS CDN redirect");
        check(ModelDownloadPolicy.resolveHttpsRedirect("https://huggingface.co/dir/a", "b").getPath().equals("/dir/b"),
                "relative HTTPS redirect");
        rejected("https://huggingface.co/a", "http://cdn.example/b");
        check(ModelDownloadPolicy.resolveHttpsRedirect("https://huggingface.co/a", "//cdn.example/b")
                .getProtocol().equals("https"), "protocol-relative redirect inherits HTTPS");
        rejected("https://huggingface.co/a", "file:///etc/passwd");
        rejected("https://huggingface.co/a", "https://user:pass@cdn.example/b");
        rejected("https://huggingface.co/a", "");
        rejected("https://huggingface.co/a", "https:///missing-host");
        rejected("http://huggingface.co/a", "https://cdn.example/b");
        System.out.println("ModelDownloadPolicyTest: 22 checks passed");
    }
}
