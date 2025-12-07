# See the build system documentation in IDF programming guide
# for more information about component CMakeLists.txt files.

idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    EMBED_FILES
        "index.html"
        "style.css"
        "script.js"
)
