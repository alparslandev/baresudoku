package com.baresudoku;

import java.util.Locale;

final class Lang {
    static String code(Locale locale) {
        String language = locale.getLanguage();
        String script = script(locale);
        if (language.equals("zh")) {
            String country = locale.getCountry();
            boolean traditional = script.isEmpty() ? country.equals("TW") || country.equals("HK") || country.equals("MO") : script.equals("Hant");
            return traditional ? "zh-Hant" : "zh-Hans";
        }
        if (language.equals("az") && script.equals("Arab")) return "azb";
        if (language.equals("iw")) return "he";
        if (language.equals("in")) return "id";
        if (language.equals("fil")) return "tl";
        if (language.equals("no") || language.equals("nn")) return "nb";
        return language;
    }

    static String script(Locale locale) {
        try {
            return locale.getScript();
        } catch (NoSuchMethodError olderThanAndroid5) {
            return "";
        }
    }

    static int index(Locale locale) {
        String code = code(locale);
        for (int i = 0; i < Texts.CODES.length; i++) if (Texts.CODES[i].equals(code)) return i;
        return code.equals("en") ? -2 : -1;
    }
}
