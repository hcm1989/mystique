#!/usr/bin/env python3
"""Fail when a second copy of the Countis leaf contract disagrees with include/leaf_contract.h."""

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "include" / "leaf_contract.h"
POLLER = ROOT / "src" / "modbus_power.cpp"
MQTT = ROOT / "include" / "mqtt_contract.h"
ARROW = "\u2192"

LEAF_RE = re.compile(
    r'static constexpr SimpleLeaf (\w+) = \{"([^"]+)", "([^"]+)", "([^"]+)", '
    r"(\d+), (-?\d+), (\d+), (\d+)\};"
)
ENERGY_RE = re.compile(
    r"static constexpr uint(?:8|16|32)_t (kEnergy\w+) = (\d+);"
)
ENERGY_TOPIC_RE = re.compile(
    r'static constexpr char kEnergyTopic\[\] = "([^"]+)";'
)


def parse_header(text):
    leaves = []
    for name, topic, leaf, unit, reg, mul, div, decimals in LEAF_RE.findall(text):
        leaves.append(
            {
                "symbol": name,
                "topic": topic,
                "name": leaf,
                "unit": unit,
                "reg": int(reg),
                "mul": int(mul),
                "div": int(div),
                "decimals": int(decimals),
            }
        )
    energy = {name: int(value) for name, value in ENERGY_RE.findall(text)}
    needed = [
        "kEnergyEaReg",
        "kEnergyResidualReg",
        "kEnergyCoarseReg",
        "kEnergyEaWords",
        "kEnergyKwhToWh",
        "kEnergyResidualDiv",
    ]
    missing = [name for name in needed if name not in energy]
    topic = ENERGY_TOPIC_RE.search(text)
    if len(leaves) != 4 or missing or topic is None:
        raise SystemExit(
            "include/leaf_contract.h is missing a SimpleLeaf or an energy constant. "
            "Edit that header, then run python3 scripts/check_leaf_contract.py."
        )
    return leaves, energy, topic.group(1)


def scale_note(leaf):
    if leaf["mul"] != 1 and leaf["div"] == 1:
        scale = "raw*%d" % leaf["mul"]
    elif leaf["mul"] == 1:
        scale = "/%d" % leaf["div"]
    else:
        scale = "raw*%d/%d" % (leaf["mul"], leaf["div"])
    return "%s %s %s" % (scale, ARROW, leaf["unit"])


def render_rows(leaves, energy):
    rows = []
    for leaf in leaves:
        rows.append(
            "| `.../%s` | FC3 %d | %s |"
            % (leaf["name"], leaf["reg"], scale_note(leaf))
        )
    rows.append(
        "| `.../energy_wh` | FC3 %d x%d, fallback %d | Ea+ *%d + rEa+/%d Wh |"
        % (
            energy["kEnergyEaReg"],
            energy["kEnergyEaWords"],
            energy["kEnergyCoarseReg"],
            energy["kEnergyKwhToWh"],
            energy["kEnergyResidualDiv"],
        )
    )
    return "\n".join(rows) + "\n"


def marker_body(text, path):
    start = "<!-- leaf-contract:start -->"
    end = "<!-- leaf-contract:end -->"
    if start not in text or end not in text:
        return None
    body = text.split(start, 1)[1].split(end, 1)[0]
    if body.startswith("\n"):
        body = body[1:]
    return body


def check_readme(text, expected, energy):
    errors = []
    body = marker_body(text, "README.md")
    if body is None:
        errors.append(
            "README.md is missing the leaf-contract markers. "
            "Do not hand-edit the frozen meter rows. "
            "Edit include/leaf_contract.h, then run python3 scripts/check_leaf_contract.py."
        )
    elif body != expected:
        errors.append(
            "README.md meter rows do not match include/leaf_contract.h. "
            "Edit include/leaf_contract.h, then run python3 scripts/check_leaf_contract.py."
        )
    if "energy_wh" in text and "25987" not in text and "50770" in text:
        errors.append(
            "README.md still names 50770 as the energy_wh source and omits 25987. "
            "The register lives in include/leaf_contract.h."
        )
    if "0.001" in text:
        errors.append(
            "README.md contains 0.001. Energy Wh is Ea+ times %d, from include/leaf_contract.h."
            % energy["kEnergyKwhToWh"]
        )
    if "first-try" in text:
        errors.append(
            "README.md still says first-try for energy_wh. "
            "Use the row generated from include/leaf_contract.h."
        )
    return errors


def agents_line(text, reg, scale_re):
    for line in text.splitlines():
        if re.search(r"\b%d\b" % reg, line) and scale_re.search(line):
            return True
    return False


def check_agents(text, leaves, energy):
    errors = []
    for leaf in leaves:
        if leaf["div"] == 1:
            scale_re = re.compile(r"raw\*%d(?!\d)" % leaf["mul"])
        elif leaf["mul"] == 1:
            scale_re = re.compile(r"/%d(?!\d)" % leaf["div"])
        else:
            scale_re = re.compile(r"raw\*%d/%d" % (leaf["mul"], leaf["div"]))
        if not agents_line(text, leaf["reg"], scale_re):
            errors.append(
                "AGENTS.md has no line that states register %d with its scale for %s. "
                "Edit include/leaf_contract.h, then run python3 scripts/check_leaf_contract.py."
                % (leaf["reg"], leaf["name"])
            )
    if str(energy["kEnergyEaReg"]) not in text:
        errors.append(
            "AGENTS.md does not mention %d. Energy starts at that register in include/leaf_contract.h."
            % energy["kEnergyEaReg"]
        )
    if "0.001" in text:
        errors.append(
            "AGENTS.md contains 0.001. Energy Wh is Ea+ times %d, from include/leaf_contract.h."
            % energy["kEnergyKwhToWh"]
        )
    return errors


def check_mqtt(text, leaves, energy_topic):
    errors = []
    topics = [leaf["topic"] for leaf in leaves]
    topics.append(energy_topic)
    for topic in topics:
        if topic in text:
            errors.append(
                "include/mqtt_contract.h repeats %s. "
                "Point the alias at include/leaf_contract.h." % topic
            )
    return errors


def check_poller(text, leaves, energy):
    errors = []
    regs = [leaf["reg"] for leaf in leaves]
    regs.extend(
        [
            energy["kEnergyEaReg"],
            energy["kEnergyResidualReg"],
            energy["kEnergyCoarseReg"],
        ]
    )
    for reg in regs:
        if re.search(r"\b%d\b" % reg, text):
            errors.append(
                "src/modbus_power.cpp repeats register %d. "
                "Call include/leaf_contract.h instead of writing the number here."
                % reg
            )
    if "0.001" in text:
        errors.append(
            "src/modbus_power.cpp contains 0.001. "
            "Use leaf_contract::energyWhFine or energyWhCoarse."
        )
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--readme", type=Path, default=ROOT / "README.md")
    parser.add_argument("--agents", type=Path, default=ROOT / "AGENTS.md")
    parser.add_argument("--poller", type=Path, default=POLLER)
    parser.add_argument("--mqtt", type=Path, default=MQTT)
    parser.add_argument("--header", type=Path, default=HEADER)
    args = parser.parse_args()

    leaves, energy, energy_topic = parse_header(args.header.read_text())
    expected = render_rows(leaves, energy)
    errors = []
    errors.extend(check_readme(args.readme.read_text(), expected, energy))
    errors.extend(check_agents(args.agents.read_text(), leaves, energy))
    errors.extend(check_poller(args.poller.read_text(), leaves, energy))
    errors.extend(check_mqtt(args.mqtt.read_text(), leaves, energy_topic))
    if errors:
        print("leaf contract check failed", file=sys.stderr)
        for err in errors:
            print("- " + err, file=sys.stderr)
        return 1
    print("leaf contract check passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
