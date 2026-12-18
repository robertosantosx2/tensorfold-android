package com.thinkoff.tensorfold;

import java.util.Locale;

/** Locale matching for offline TTS voices. Prefer the user's full locale (for example es-ES), then language-only. */
final class SpeechLocalePolicy {
    private SpeechLocalePolicy() {}

    static int score(Locale requested, Locale candidate) {
        if (requested == null || candidate == null) return 0;
        String language = requested.getLanguage();
        if (language.isEmpty() || !language.equalsIgnoreCase(candidate.getLanguage())) return 0;
        String country = requested.getCountry();
        if (!country.isEmpty() && country.equalsIgnoreCase(candidate.getCountry())) return 2;
        return 1;
    }
}
