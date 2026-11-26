# nrfutil "dfu genpkg" (firmware.zip) can crash on Windows (exit 0xC0000005).
# LowMesh RAK4631-based boards are flashed via firmware.uf2 from platformio-custom.py instead.
Import("env")

board = env.BoardConfig()
build = board.manifest.get("build", {})
build["recipe.objcopy.zip.pattern"] = (
    '"{sys.executable}" -c "open(r\\"{build.path}/{build.project_name}.zip\\", \\"wb\\").write(b\\"PK\\\\x05\\\\x06\\" + b\\"\\\\x00\\" * 18)"'
)
board.manifest["build"] = build
