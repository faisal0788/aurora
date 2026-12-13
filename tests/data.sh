# Keep all automatically created files, including mission saves, in work/.
# Some host writes bypass the mod directory. Never hardlink mutable game data.
qa_data="$PWD/work/qa-data"
mkdir -p "$qa_data"
if [[ ! -f "$qa_data/.prepared" ]]; then
    (
        cd "$YR_NATIVE/game"
        tar --dereference --exclude='*.[sS][aA][vV]' --exclude='SavesDir' -cf - .
    ) | tar -C "$qa_data" -xf -
    touch "$qa_data/.prepared"
fi
