#!/bin/bash

# Script to create video from frames using ffmpeg
# Usage: ./make_video.sh [output_name] [fps]

set -e

OUTPUT_NAME="${1:-crossfade_4s_24fps}"
FPS="${2:-24}"
FRAMES_DIR="frames"
OUTPUT_FILE="${OUTPUT_NAME}.mp4"

# Check if ffmpeg is installed
if ! command -v ffmpeg >/dev/null 2>&1; then
    echo "Error: ffmpeg is not installed. Please install ffmpeg to create videos."
    exit 1
fi

# Check if frames directory exists
if [ ! -d "$FRAMES_DIR" ]; then
    echo "Error: Frames directory '$FRAMES_DIR' not found."
    exit 1
fi

# Check if frames exist
FRAME_COUNT=$(ls -1 "$FRAMES_DIR"/frame_*.png 2>/dev/null | wc -l)
if [ "$FRAME_COUNT" -eq 0 ]; then
    echo "Error: No frame files found in '$FRAMES_DIR'."
    exit 1
fi

echo "Found $FRAME_COUNT frames in '$FRAMES_DIR'"
echo "Creating video: $OUTPUT_FILE at ${FPS} fps"

# Create video using ffmpeg
ffmpeg -y \
    -framerate "$FPS" \
    -i "$FRAMES_DIR/frame_%03d.png" \
    -c:v libx264 \
    -pix_fmt yuv420p \
    -vf "scale=trunc(iw/2)*2:trunc(ih/2)*2" \
    "$OUTPUT_FILE"

if [ $? -eq 0 ]; then
    echo "Video created successfully: $OUTPUT_FILE"

    # Get file size
    if command -v du >/dev/null 2>&1; then
        FILE_SIZE=$(du -h "$OUTPUT_FILE" | cut -f1)
        echo "File size: $FILE_SIZE"
    fi

    # Get video info
    if command -v ffprobe >/dev/null 2>&1; then
        echo "Video information:"
        ffprobe -v quiet -print_format json -show_format -show_streams "$OUTPUT_FILE" | \
            python3 -c "
import sys, json
data = json.load(sys.stdin)
if 'streams' in data and data['streams']:
    stream = data['streams'][0]
    print(f\"  Resolution: {stream.get('width', 'N/A')}x{stream.get('height', 'N/A')}\")
    print(f\"  Duration: {data['format'].get('duration', 'N/A')} seconds\")
    print(f\"  Bitrate: {data['format'].get('bit_rate', 'N/A')} bps\")
"
    fi
else
    echo "Error: Failed to create video."
    exit 1
fi