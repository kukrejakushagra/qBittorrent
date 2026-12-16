# libtorrent4j calls into Java from native code through SWIG. Keep those classes as they are.
-keep class org.libtorrent4j.swig.** { *; }
-keep class org.libtorrent4j.** { *; }
