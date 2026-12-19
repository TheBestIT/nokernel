import argparse, json, os
from readline import append_history_file

SIGNATURE = [0x6E, 0x4B, 0x65, 0x72, 0x46, 0x4D, 0x61, 0x70] # "nKerFMap"

def main():
    parser = argparse.ArgumentParser(description="Generate nkloc file")
    parser.add_argument("source", type=str, help="Source JSON file")
    parser.add_argument("destination", type=str, help="Destination of nkloc file")

    args = parser.parse_args()
    if not os.path.exists(args.source):
        print(f"No such file: {args.source}")
        return 1

    if not os.path.isdir(args.destination):
        print(f"No such directory: {args.destination}")
        return 1

    source_raw_file = open(args.source, "r");

    try:
        source_json = json.load(source_raw_file);
    except json.JSONDecodeError:
        print(f"Invalid source file: {args.source}")
        source_raw_file.close()
        return 1

    source_raw_file.close()

    nklocData = SIGNATURE

    locale_version = source_json.get("version")
    locale_name = source_json.get("name")

    if locale_version is None or locale_name is None:
        print(f"Invalid locale version or name in source file: {args.source}")
        return 1

    if locale_version <= 0 or locale_version > 255:
        print(f"Locale version must be between 1 and 255 in source file: {args.source}")
        return 1

    if len(locale_name) != 2:
        print(f"Locale name must be 2 characters in source file: {args.source}")
        return 1

    locale_keys = source_json.get("keys")
    if locale_keys is None:
        print(f"Missing Key entries from source file: {args.source}")
        return 1

    locale_keycount = len(locale_keys)
    destination_filename = f"{locale_name}.nkloc"

    print(f"Generating Locale file '{destination_filename}' from configs at source '{args.source}':")
    print(f"\t- Version: {locale_version}")
    print(f"\t- Name: {locale_name}")
    print(f"\t- Keycount: {locale_keycount}")

    nklocData.append(locale_version)
    nklocData.append(locale_keycount)
    for c in locale_name: nklocData.append(ord(c))

    if len(nklocData) != 12:
        print(f"Error while populating nklocData Header: expected size is 12, got {len(nklocData)}")
        return 1

    for key in locale_keys:
        for level in key[0]:
            if isinstance(level, str): nklocData.append(ord(level))
            else: nklocData.append(0)
        nklocData.append(key[1])

    if (len(nklocData) - 12) / (locale_keycount * 5) != 1:
        print(f"Error while populating nklocData key entries: expected size is {locale_keycount * 5}, got {len(nklocData) - 12}")
        return 1

    destination = args.destination if args.destination[-1] == '/' else f"{args.destination}/"

    print(f"Success. Saving to {destination}{destination_filename}")

    with open(f"{destination}{destination_filename}", "wb") as out:
        out.seek(0)
        for v in nklocData: out.write(v.to_bytes())
        out.close()

    return 0

if __name__ == "__main__":
    exit(main())
