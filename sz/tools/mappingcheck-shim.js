// Wird von bitedj-sz-mappingcheck vor den Skripten des Mappings geladen.
// Ersetzt das globale "engine" durch einen Durchreicher, der jeden Zugriff auf
// ein Control als Zeile "USE <funktion> <gruppe> <key>" meldet. Nötig, weil die
// Anwendung nur lesende Zugriffe auf unbekannte Controls meldet:
// engine.setValue() und engine.setParameter() auf ein Control, das es nicht
// gibt, tun stillschweigend nichts.
(function(global) {
    const real = global.engine;
    const seen = new Set();
    const wrapped = {};
    global.engine = new Proxy(real, {
        get: function(target, name) {
            const member = target[name];
            if (typeof member !== "function") {
                return member;
            }
            if (!wrapped[name]) {
                wrapped[name] = function(...args) {
                    if (typeof args[0] === "string" && typeof args[1] === "string") {
                        const line = "USE " + name + " " + args[0] + " " + args[1];
                        if (!seen.has(line)) {
                            seen.add(line);
                            console.warn(line);
                        }
                        // Ein lesender Zugriff lässt die Anwendung selbst sagen, ob es
                        // das Control gibt ("Unknown control ..."). Sie kennt dabei auch
                        // die alten Namen (Aliase) und die Deck-Umschaltung von Bite DJ.
                        const control = args[0] + " " + args[1];
                        if (!seen.has(control)) {
                            seen.add(control);
                            target.getValue(args[0], args[1]);
                        }
                    }
                    return member.apply(target, args);
                };
            }
            return wrapped[name];
        },
    });
})(this);
