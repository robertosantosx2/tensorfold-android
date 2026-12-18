package com.thinkoff.tensorfold;

import java.util.Locale;

public final class SpeechLocalePolicyTest {
    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    public static void main(String[] args) {
        Locale esEs = Locale.forLanguageTag("es-ES");
        check(SpeechLocalePolicy.score(esEs, Locale.forLanguageTag("es-ES")) == 2, "exact Spanish locale");
        check(SpeechLocalePolicy.score(esEs, Locale.forLanguageTag("es-MX")) == 1, "same language fallback");
        check(SpeechLocalePolicy.score(esEs, Locale.forLanguageTag("en-US")) == 0, "reject different language");
        check(SpeechLocalePolicy.score(esEs, null) == 0, "reject missing voice locale");
        check(SpeechLocalePolicy.score(Locale.forLanguageTag("es"), Locale.forLanguageTag("es-ES")) == 1,
                "language-only request accepts regional voice");
    }
}
