import json
import subprocess
import sys
import time
from collections import Counter
from pathlib import Path

import numpy
import pyautogui
from PIL import ImageGrab

SIDEBAR_COLOR = (36, 31, 26)
CAPTION_COLOR = (242, 238, 231)
COLOR_TOLERANCE = 3
SIDEBAR_WIDTH = 220
HEADER_HEIGHT = 56
SIDEBAR_TREE_TOP_PAD = 16
SIDEBAR_ITEM_HEIGHT = 34
SIDEBAR_GROUP_HEADER_ROWS = 1
SALES_METRIC_COUNT = 4
MALL_CONNECTION_CHECK_MALLS = ('naver', 'coupang', 'cafe24')
CONNECTION_CHECK_MALL = 'coupang'
CAPTION_HEIGHT = 40
CAPTION_BOTTOM_LINE = 1
CAPTION_MIN_COLUMNS = 200
DEMO_MALL_COUNT = 4
DEMO_RESPONSE_DELAY_MS = 600
DEMO_RESPONSE_STEP_MS = 350
MS_PER_SECOND = 1000
WAIT_SECONDS = 30
POLL_SECONDS = 1
SETTLE_SECONDS = 2
DRAG_GRIP = (60, 20)
DRAG_OFFSET = (150, 100)
DRAG_SECONDS = 1.0


def grab():
    return ImageGrab.grab()


def color_mask(image, color):
    pixels = numpy.asarray(image.convert('RGB')).astype(int)
    return numpy.abs(pixels - numpy.array(color)).max(axis=2) <= COLOR_TOLERANCE


def runs(mask):
    padded = numpy.pad(mask, ((0, 0), (1, 1))).astype(numpy.int8)
    edges = numpy.diff(padded, axis=1)
    lines, starts = numpy.nonzero(edges == 1)
    ends = numpy.nonzero(edges == -1)[1]
    return lines, starts, ends - starts


def find_sidebar(image, scale):
    rows, lefts, lengths = runs(color_mask(image, SIDEBAR_COLOR))
    full = numpy.abs(lengths - SIDEBAR_WIDTH * scale) <= scale
    if not full.any():
        return None
    left = int(numpy.bincount(lefts[full]).argmax())
    top = int(rows[full][lefts[full] == left].min())
    return [left, top]


def connection_item_point(sidebar, scale):
    row = (SIDEBAR_GROUP_HEADER_ROWS + SALES_METRIC_COUNT + SIDEBAR_GROUP_HEADER_ROWS +
           MALL_CONNECTION_CHECK_MALLS.index(CONNECTION_CHECK_MALL))
    item_center_y = HEADER_HEIGHT + SIDEBAR_TREE_TOP_PAD + row * SIDEBAR_ITEM_HEIGHT + SIDEBAR_ITEM_HEIGHT / 2
    return [(sidebar[0] + SIDEBAR_WIDTH * scale / 2) / scale, (sidebar[1] + item_center_y * scale) / scale]


def caption_runs(image, scale):
    columns, tops, lengths = runs(color_mask(image, CAPTION_COLOR).T)
    fits = numpy.abs(lengths - (CAPTION_HEIGHT - CAPTION_BOTTOM_LINE) * scale) <= scale
    return set(zip(columns[fits].tolist(), tops[fits].tolist(), lengths[fits].tolist()))


def find_caption(image, dashboard_runs, scale):
    dialog_runs = caption_runs(image, scale) - dashboard_runs
    if not dialog_runs:
        return None
    top, count = Counter(run[1] for run in dialog_runs).most_common(1)[0]
    if count < CAPTION_MIN_COLUMNS:
        return None
    columns = [run[0] for run in dialog_runs if run[1] == top]
    length = max(run[2] for run in dialog_runs if run[1] == top)
    return [min(columns), top, max(columns), top + length - 1]


def wait_for_sidebar(scale):
    deadline = time.time() + WAIT_SECONDS
    while time.time() < deadline:
        image = grab()
        sidebar = find_sidebar(image, scale)
        if sidebar is not None:
            return image, sidebar
        time.sleep(POLL_SECONDS)
    return grab(), None


def wait_until_stable():
    deadline = time.time() + WAIT_SECONDS
    previous = numpy.asarray(grab())
    while time.time() < deadline:
        time.sleep(POLL_SECONDS)
        image = grab()
        current = numpy.asarray(image)
        if numpy.array_equal(previous, current):
            return image, True
        previous = current
    return grab(), False


def wait_for_caption(dashboard_runs, scale):
    deadline = time.time() + WAIT_SECONDS
    while time.time() < deadline:
        image = grab()
        caption = find_caption(image, dashboard_runs, scale)
        if caption is not None:
            return image, caption
        time.sleep(POLL_SECONDS)
    return grab(), None


def demo_load_seconds():
    total_ms = sum(DEMO_RESPONSE_DELAY_MS + order * DEMO_RESPONSE_STEP_MS for order in range(DEMO_MALL_COUNT))
    return total_ms / MS_PER_SECOND


def capture_dashboard(out_dir, prefix, scale, result):
    image, sidebar = wait_for_sidebar(scale)
    result['sidebarFirstSeen'] = sidebar
    if sidebar is None:
        image.save(out_dir / f'{prefix}-1-dashboard.png')
        return None

    time.sleep(demo_load_seconds())
    image, stable = wait_until_stable()
    result['dashboardStable'] = stable
    sidebar = find_sidebar(image, scale)
    result['sidebar'] = sidebar
    if sidebar is None:
        image.save(out_dir / f'{prefix}-1-dashboard.png')
        return None

    point = connection_item_point(sidebar, scale)
    result['connectionItemPoint'] = point
    pyautogui.moveTo(point[0], point[1])
    time.sleep(SETTLE_SECONDS)
    image = grab()
    image.save(out_dir / f'{prefix}-1-dashboard.png')
    return caption_runs(image, scale)


def main():
    app_path, out_dir, prefix = sys.argv[1], Path(sys.argv[2]), sys.argv[3]
    out_dir.mkdir(parents=True, exist_ok=True)
    pyautogui.FAILSAFE = False
    result = {'prefix': prefix}

    with open(out_dir / f'{prefix}-app.log', 'w') as log:
        app = subprocess.Popen([app_path], stdout=log, stderr=subprocess.STDOUT)
        try:
            time.sleep(SETTLE_SECONDS)
            image = grab()
            result['screenPixels'] = list(image.size)
            result['screenPoints'] = list(pyautogui.size())
            scale = image.size[0] / pyautogui.size()[0]
            result['scale'] = scale

            dashboard_runs = capture_dashboard(out_dir, prefix, scale, result)
            if dashboard_runs is None:
                return result

            point = result['connectionItemPoint']
            pyautogui.click(point[0], point[1])
            image, before = wait_for_caption(dashboard_runs, scale)
            image.save(out_dir / f'{prefix}-2-connection-dialog.png')
            result['captionBefore'] = before
            if before is None:
                return result

            start_x = (before[0] + DRAG_GRIP[0] * scale) / scale
            start_y = (before[1] + DRAG_GRIP[1] * scale) / scale
            pyautogui.moveTo(start_x, start_y)
            pyautogui.mouseDown()
            pyautogui.moveTo(start_x + DRAG_OFFSET[0], start_y + DRAG_OFFSET[1], duration=DRAG_SECONDS)
            pyautogui.mouseUp()
            time.sleep(SETTLE_SECONDS)

            image = grab()
            image.save(out_dir / f'{prefix}-3-dragged.png')
            after = find_caption(image, dashboard_runs, scale)
            result['captionAfter'] = after
            if after is None:
                return result
            moved = [(after[0] - before[0]) / scale, (after[1] - before[1]) / scale]
            result['movedPoints'] = moved
            result['moved'] = abs(moved[0] - DRAG_OFFSET[0]) <= CAPTION_HEIGHT and abs(moved[1] - DRAG_OFFSET[1]) <= CAPTION_HEIGHT

            pyautogui.press('esc')
            time.sleep(SETTLE_SECONDS)
            image = grab()
            image.save(out_dir / f'{prefix}-4-closed.png')
            result['closedByEscape'] = find_caption(image, dashboard_runs, scale) is None
            return result
        finally:
            app.kill()
            app.wait()


if __name__ == '__main__':
    outcome = main()
    print(json.dumps(outcome, indent=2))
    Path(sys.argv[2], f'{sys.argv[3]}-result.json').write_text(json.dumps(outcome, indent=2))
