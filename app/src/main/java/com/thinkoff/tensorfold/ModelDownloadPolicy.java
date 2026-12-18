package com.thinkoff.tensorfold;

import java.io.IOException;
import java.net.URL;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Pure-Java checks for resumable model downloads; independent of Android and network access. */
final class ModelDownloadPolicy {
    private static final Pattern CONTENT_RANGE = Pattern.compile("(?i)^bytes\\s+(\\d+)-(\\d+)/(\\d+)$");

    private ModelDownloadPolicy() {}

    static boolean validContentRange(String header, long requestedStart, long expectedSize) {
        if (header == null || requestedStart <= 0 || expectedSize <= requestedStart) return false;
        Matcher m = CONTENT_RANGE.matcher(header.trim());
        if (!m.matches()) return false;
        try {
            long start = Long.parseLong(m.group(1));
            long end = Long.parseLong(m.group(2));
            long total = Long.parseLong(m.group(3));
            return start == requestedStart && end >= start && end < total && total == expectedSize;
        } catch (NumberFormatException e) {
            return false;
        }
    }

    static URL requireHttps(String value) throws IOException {
        URL url = new URL(value);
        if (!"https".equalsIgnoreCase(url.getProtocol()) || url.getHost() == null || url.getHost().isEmpty()
                || url.getUserInfo() != null) {
            throw new IOException("Refusing an unsafe model download URL");
        }
        return url;
    }

    static URL resolveHttpsRedirect(String current, String location) throws IOException {
        if (location == null || location.trim().isEmpty()) throw new IOException("Redirect without Location");
        URL next = new URL(requireHttps(current), location);
        return requireHttps(next.toString());
    }
}
