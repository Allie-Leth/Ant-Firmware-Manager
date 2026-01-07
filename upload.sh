#!/bin/bash
# Upload firmware release to ant-fileserver
# Usage: ./upload.sh [version] [--notes "Release notes"]
#
# Environment variables:
#   FILESERVER_URL     - Base URL of ant-fileserver (default: http://localhost:5000)
#   FILESERVER_API_KEY - API key for authentication (default: dev-key)

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Defaults
FILESERVER_URL="${FILESERVER_URL:-http://localhost:5000}"
FILESERVER_API_KEY="${FILESERVER_API_KEY:-dev-key}"
PROJECT="ant-nexus-fwmgr"

usage() {
    echo "Usage: $0 [version] [options]"
    echo ""
    echo "Upload firmware release to ant-fileserver."
    echo ""
    echo "Arguments:"
    echo "  version     Version to upload (e.g., 0.0.1). If omitted, uses latest in release/"
    echo ""
    echo "Options:"
    echo "  --notes     Release notes (default: from git log)"
    echo "  --channel   Release channel: stable, beta, dev (default: stable)"
    echo "  --mandatory Mark update as mandatory (default: false)"
    echo "  --dry-run   Show what would be uploaded without uploading"
    echo ""
    echo "Environment:"
    echo "  FILESERVER_URL     Base URL (default: http://localhost:5000)"
    echo "  FILESERVER_API_KEY API key for authentication (default: dev-key)"
    echo ""
    echo "Example:"
    echo "  FILESERVER_API_KEY=my-key ./upload.sh 0.0.1 --notes 'Initial release'"
    echo ""
}

# Parse arguments
VERSION=""
RELEASE_NOTES=""
CHANNEL="stable"
MANDATORY="false"
DRY_RUN=false

while [[ $# -gt 0 ]]; do
    case $1 in
        --notes)
            RELEASE_NOTES="$2"
            shift 2
            ;;
        --channel)
            CHANNEL="$2"
            shift 2
            ;;
        --mandatory)
            MANDATORY="true"
            shift
            ;;
        --dry-run)
            DRY_RUN=true
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            if [[ -z "$VERSION" ]]; then
                VERSION="$1"
            else
                echo -e "${RED}Unknown argument: $1${NC}"
                usage
                exit 1
            fi
            shift
            ;;
    esac
done

# Find version to upload
if [[ -z "$VERSION" ]]; then
    # Find latest version in release/
    if [[ ! -d "release" ]]; then
        echo -e "${RED}Error: No release/ directory. Run './build.sh release' first.${NC}"
        exit 1
    fi
    VERSION=$(ls -1 release/ | sort -V | tail -1)
    if [[ -z "$VERSION" ]]; then
        echo -e "${RED}Error: No releases found in release/. Run './build.sh release' first.${NC}"
        exit 1
    fi
fi

RELEASE_DIR="release/${VERSION}"

# Validate release exists
if [[ ! -d "$RELEASE_DIR" ]]; then
    echo -e "${RED}Error: Release ${VERSION} not found at ${RELEASE_DIR}${NC}"
    echo "Available releases:"
    ls -1 release/ 2>/dev/null || echo "  (none)"
    exit 1
fi

if [[ ! -f "${RELEASE_DIR}/firmware.bin" ]]; then
    echo -e "${RED}Error: firmware.bin not found in ${RELEASE_DIR}${NC}"
    exit 1
fi

if [[ ! -f "${RELEASE_DIR}/metadata.json" ]]; then
    echo -e "${RED}Error: metadata.json not found in ${RELEASE_DIR}${NC}"
    exit 1
fi

# Read metadata
DEVICE_TYPE=$(jq -r '.device_type' "${RELEASE_DIR}/metadata.json")
CHECKSUM=$(jq -r '.checksum' "${RELEASE_DIR}/metadata.json")
FILE_SIZE=$(jq -r '.file_size' "${RELEASE_DIR}/metadata.json")

# Default release notes from git
if [[ -z "$RELEASE_NOTES" ]]; then
    RELEASE_NOTES=$(git log -1 --pretty=format:"%s" 2>/dev/null || echo "Release ${VERSION}")
fi

echo -e "${GREEN}Uploading ${PROJECT} v${VERSION}${NC}"
echo "  Device:   ${DEVICE_TYPE}"
echo "  Size:     ${FILE_SIZE} bytes"
echo "  Checksum: ${CHECKSUM:0:16}..."
echo "  Channel:  ${CHANNEL}"
echo "  Notes:    ${RELEASE_NOTES}"
echo "  Server:   ${FILESERVER_URL}"
echo ""

if [[ "$DRY_RUN" == "true" ]]; then
    echo -e "${YELLOW}Dry run - not uploading${NC}"
    exit 0
fi

# Login to get JWT token
echo -e "${GREEN}Authenticating with fileserver...${NC}"
LOGIN_RESPONSE=$(curl -s -w "\n%{http_code}" \
    -X POST \
    -H "Content-Type: application/json" \
    -d "{\"api_key\": \"${FILESERVER_API_KEY}\"}" \
    "${FILESERVER_URL}/api/v1/auth/login")

LOGIN_CODE=$(echo "$LOGIN_RESPONSE" | tail -1)
LOGIN_BODY=$(echo "$LOGIN_RESPONSE" | head -n -1)

if [[ "$LOGIN_CODE" != "200" ]]; then
    echo -e "${RED}Authentication failed (HTTP ${LOGIN_CODE})${NC}"
    echo "$LOGIN_BODY"
    exit 1
fi

FILESERVER_TOKEN=$(echo "$LOGIN_BODY" | jq -r '.access_token')
if [[ -z "$FILESERVER_TOKEN" || "$FILESERVER_TOKEN" == "null" ]]; then
    echo -e "${RED}Failed to extract access token from response${NC}"
    echo "$LOGIN_BODY"
    exit 1
fi

# Base64 encode firmware to temp file
echo -e "${GREEN}Encoding firmware...${NC}"
B64_FILE=$(mktemp)
PAYLOAD_FILE=$(mktemp)
trap "rm -f $B64_FILE $PAYLOAD_FILE" EXIT

base64 -w0 "${RELEASE_DIR}/firmware.bin" > "$B64_FILE"

# Build JSON payload using --rawfile to handle large base64 data
jq -n \
    --arg version "$VERSION" \
    --rawfile firmware_b64 "$B64_FILE" \
    --arg checksum "$CHECKSUM" \
    --arg release_notes "$RELEASE_NOTES" \
    --arg channel "$CHANNEL" \
    --argjson mandatory "$MANDATORY" \
    '{
        version: $version,
        firmware_b64: ($firmware_b64 | rtrimstr("\n")),
        checksum: $checksum,
        release_notes: $release_notes,
        channel: $channel,
        mandatory: $mandatory
    }' > "$PAYLOAD_FILE"

# Upload
echo -e "${GREEN}Uploading to fileserver...${NC}"
RESPONSE=$(curl -s -w "\n%{http_code}" \
    -X POST \
    -H "Content-Type: application/json" \
    -H "Authorization: Bearer ${FILESERVER_TOKEN}" \
    -d @"$PAYLOAD_FILE" \
    "${FILESERVER_URL}/api/v1/firmware/${PROJECT}/${DEVICE_TYPE}/upload")

HTTP_CODE=$(echo "$RESPONSE" | tail -1)
BODY=$(echo "$RESPONSE" | head -n -1)

if [[ "$HTTP_CODE" == "204" ]]; then
    echo -e "${GREEN}Upload successful!${NC}"
    echo ""
    echo "Firmware available at:"
    echo "  ${FILESERVER_URL}/api/v1/firmware/${PROJECT}/${DEVICE_TYPE}/${VERSION}/download"
elif [[ "$HTTP_CODE" == "409" ]]; then
    echo -e "${YELLOW}Version ${VERSION} already exists on server${NC}"
    exit 1
else
    echo -e "${RED}Upload failed (HTTP ${HTTP_CODE})${NC}"
    echo "$BODY"
    exit 1
fi
