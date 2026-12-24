"""List level actors that belong to more than one Data Layer and show them in a popup.

Run in the editor: Tools > Execute Python Script, or the console command
    py "<project>/Content/Python/find_multi_data_layer_actors.py"
"""
import unreal

POPUP_MAX_LINES = 40  # the full list always goes to the Output Log


def _layer_name(entry):
    """Readable name from whatever Python returns for a soft asset reference."""
    if entry is None:
        return None

    for getter in ("get_asset_name", "get_name"):
        fn = getattr(entry, getter, None)
        if fn is None:
            continue
        try:
            name = str(fn())
        except Exception:
            continue
        if name and name != "None":
            return name

    try:
        loaded = entry.get()
        if loaded:
            return loaded.get_name()
    except Exception:
        pass

    text = str(entry)
    if not text or text == "None":
        return None
    return text.rsplit(".", 1)[-1]


def _layers_from_actor_property(actor):
    """Layers assigned directly on the actor (AActor::DataLayerAssets)."""
    entries = actor.get_editor_property("data_layer_assets")
    names = [_layer_name(entry) for entry in entries]
    return sorted({name for name in names if name})


def _layers_from_subsystem():
    """Fallback. Also counts layers inherited through a Level Instance."""
    dl_sub = unreal.get_editor_subsystem(unreal.DataLayerEditorSubsystem)
    per_actor = {}
    for instance in dl_sub.get_all_data_layers():
        label = instance.get_data_layer_short_name()
        for actor in dl_sub.get_actors_from_data_layer(instance):
            per_actor.setdefault(actor, set()).add(label)
    return {actor: sorted(names) for actor, names in per_actor.items()}


def find_actors_with_multiple_data_layers():
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = actor_sub.get_all_level_actors()

    found = []
    try:
        for actor in actors:
            layers = _layers_from_actor_property(actor)
            if len(layers) > 1:
                found.append((actor, layers))
    except Exception as exc:
        unreal.log_warning(
            "Reading data_layer_assets failed (%s). "
            "Using the DataLayerEditorSubsystem instead." % exc)
        found = [(actor, layers)
                 for actor, layers in _layers_from_subsystem().items()
                 if len(layers) > 1]

    return len(actors), found


def main():
    total, found = find_actors_with_multiple_data_layers()
    found.sort(key=lambda item: item[0].get_actor_label().lower())

    lines = []
    for actor, layers in found:
        lines.append("%s  [%s]  ->  %s" % (
            actor.get_actor_label(),
            actor.get_class().get_name(),
            ", ".join(layers)))

    unreal.log("Data layer check: %d of %d actors are on more than one data layer."
               % (len(found), total))
    for line in lines:
        unreal.log(line)

    if found:
        actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        actor_sub.set_selected_level_actors([actor for actor, _ in found])

        shown = lines[:POPUP_MAX_LINES]
        if len(lines) > POPUP_MAX_LINES:
            shown.append("... and %d more (see Output Log)" % (len(lines) - POPUP_MAX_LINES))
        message = ("%d of %d actors are on multiple data layers "
                   "(now selected in the level):\n\n%s"
                   % (len(found), total, "\n".join(shown)))
    else:
        message = "Checked %d actors. None are on more than one data layer." % total

    unreal.EditorDialog.show_message(
        unreal.Text("Data Layer Check"),
        unreal.Text(message),
        unreal.AppMsgType.OK)


if __name__ == "__main__":
    main()
