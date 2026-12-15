sed -e '/renderedCard = (input, image)/a\
        Click.renders += 1; Click.selected = input.observations.map { $0.field.rawValue }.joined(); Click.hasMap = input.mapID != nil
' -e '/map.load(request)$/a\
                Click.mapActive = request != nil
' Card.swift > ClickHost.swift
cat "$here/Click.swift" >> ClickHost.swift
swiftc -parse-as-library -swift-version 5 -I "$bin/Modules" "$bin"/DogWalkCore.build/*.swift.o Models.swift Settings.swift "$r/DogWalk/Services/MapCoordinateBridge.swift" "$r/DogWalk/Theme/DogWalkTheme.swift" ClickHost.swift "$here/Memory.swift" -o ClickHost
./ClickHost "$here"
