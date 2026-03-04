#!/usr/bin/env bash

# ZeroTier Waybar widget — shows network status + assigned IPs
# Usage: Add to waybar config as a custom module
#
# "custom/zerotier": {
#     "exec": "/path/to/zt-waybar.sh",
#     "return-type": "json",
#     "interval": 10
# }

AUTH_TOKEN_PATH="/var/lib/zerotier-one/authtoken.secret"
API_BASE="http://localhost:9993"

# Read auth token
if [ ! -r "$AUTH_TOKEN_PATH" ]; then
    echo '{"text": "ZT ❌", "tooltip": "Cannot read auth token", "class": "error"}'
    exit 0
fi

AUTH_TOKEN=$(cat "$AUTH_TOKEN_PATH")

# Check if ZeroTier service is running by hitting /status
status_json=$(curl -s -H "X-ZT1-Auth: $AUTH_TOKEN" "$API_BASE/status" 2>/dev/null)

if [ $? -ne 0 ] || [ -z "$status_json" ]; then
    echo '{"text": "ZT ❌", "tooltip": "ZeroTier not running", "class": "stopped"}'
    exit 0
fi

# Check if online
online=$(echo "$status_json" | jq -r '.online')

if [ "$online" != "true" ]; then
    echo '{"text": "ZT ● Offline", "tooltip": "ZeroTier is offline", "class": "offline"}'
    exit 0
fi

# Get networks
networks_json=$(curl -s -H "X-ZT1-Auth: $AUTH_TOKEN" "$API_BASE/network" 2>/dev/null)

if [ $? -ne 0 ] || [ -z "$networks_json" ]; then
    echo '{"text": "ZT ● No Networks", "tooltip": "Could not fetch networks", "class": "error"}'
    exit 0
fi

net_count=$(echo "$networks_json" | jq 'length')

if [ "$net_count" -eq 0 ]; then
    echo '{"text": "ZT ● No Networks", "tooltip": "Not joined to any network", "class": "disconnected"}'
    exit 0
fi

# Collect all assigned IPs across networks
ips=""
tooltip_lines="ZeroTier Networks:\n"

while IFS= read -r net; do
    name=$(echo "$net" | jq -r '.name // "unnamed"')
    nwid=$(echo "$net" | jq -r '.id')
    status=$(echo "$net" | jq -r '.status')
    addrs=$(echo "$net" | jq -r '.assignedAddresses[]?' | sed 's|/.*||' | tr '\n' ' ')

    tooltip_lines+="─────────────────────\n"
    tooltip_lines+="$name ($nwid)\n"
    tooltip_lines+="Status: $status\n"

    if [ -n "$addrs" ]; then
        tooltip_lines+="IPs: $addrs\n"
        if [ -z "$ips" ]; then
            ips="$addrs"
        else
            ips="$ips $addrs"
        fi
    else
        tooltip_lines+="IPs: none\n"
    fi
done < <(echo "$networks_json" | jq -c '.[]')

# Trim trailing space
ips=$(echo "$ips" | xargs)

if [ -z "$ips" ]; then
    ips="No IP"
fi

# Escape for JSON
tooltip_escaped=$(echo -e "$tooltip_lines" | sed ':a;N;$!ba;s/\n/\\n/g' | sed 's/"/\\"/g')

echo "{\"text\": \"󰖟 $ips\", \"tooltip\": \"$tooltip_escaped\", \"class\": \"connected\"}"
