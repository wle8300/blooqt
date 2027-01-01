# Shared by application builds and the working-tree Cabin parity check.
stage_adapter() {
    local root="$1" target="$2" dest="$3"
    sed "1s/namespace app/namespace $target/" "$root/host/entry.blood" > "$dest/entry.blood"
    # Existing apps have no text fields. Apps opt into text editing by
    # implementing update_text in text.blood, without changing their Action.
    if [[ ! -f "$dest/text.blood" ]]; then
        printf '\npriv fn update_text(mut s: State, action: Action, text: str) {}\n' >> "$dest/entry.blood"
    fi
    symbols=$(sed -n 's/^BQT_API(\(.*\))$/"\1"/p' host/exports.def | paste -sd, -)
}
