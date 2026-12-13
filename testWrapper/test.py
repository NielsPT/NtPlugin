"""
@file ntPlugin.py
@author Niels Thøgersen (niels.thoegersen@gmail.com)
@brief Genarates test vectors for unittest of NTplugin components and analyzes
and plots results.
@version 0.1

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU Affero General Public License as published by the Free
Software Foundation, either version 3 of the License, or (at your option) any
later version.
This program is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more
details.
You should have received a copy of the GNU Affero General Public License
along with this program. If not, see <https://www.gnu.org/licenses/>.
"""

import os
import subprocess as sp
import sys
import argparse
import shutil
import platform
import json
import time
from copy import deepcopy
lazy import multiprocessing as mp
lazy from itertools import repeat
lazy import numpy as np
lazy from matplotlib import pyplot as p
lazy from scipy import signal as s
lazy import colorednoise as cn

SEPARATOR = "."
EXPECTED_DIR = "in"
OUT_DIR = "out"
STIMULI = [
    "impulse",
    "linearSweep",
    "syncSweep",
    "dynamic_alternating",
    "dynamic_matched",
    "whiteNoise",
    "pinkNoise",
    "sin1kHz",
    "sin10kHz",
    "sin100Hz",
    "dualSin100Hz10kHz",
]
FILE_DIR = os.path.dirname(__file__)

BLACK = "\033[0m"
RED = "\033[31m"
GREEN = "\033[32m"
YELLOW = "\033[33m"
BLUE = "\033[34m"


def generateImpulse(n: int) -> np.ndarray:
    """
    Generates an impulse stimulus.

    Args:
        n (int): Length of result

    Returns:
        np.ndarray: Impulse.
    """
    x = np.zeros(n)
    x[0] = 1
    return x


def generateBurstSine(
    fs: float,
    t: float,
    f: float = 10e3,
    nBursts: int = 2,
    lowLevel: float = 0.25,
    highLevel: float = 1,
) -> np.ndarray:
    """
    Generates a sine ware a 'f' Hz, who's level steps between 'lowLevel' and
    'highLevel'.

    Args:
        fs (float): Sample rate.
        t (float): Length of result is seconds.
        f (float, optional): Frequency of result. Defaults to 10e3.
        nBursts (int, optional): Number of bursts. Defaults to 2.
        lowLevel (float, optional): Low level between bursts. Defaults to 0.25.
        highLevel (float, optional): Level during burst. Defaults to 1.

    Returns:
        np.ndarray: Generated, bursting sine wave.
    """
    n = int(t * fs)
    nAx = np.array(range(n))
    y = np.sin(2 * np.pi * f * nAx / fs)
    nBlocks = 2 * nBursts + 1
    nPrBlock = int(n / nBlocks)
    iSample = 0
    for iBlock in range(nBlocks):
        if np.fmod(iBlock, 2) == 0:
            y[iSample : (iSample + nPrBlock)] *= lowLevel
        else:
            y[iSample : (iSample + nPrBlock)] *= highLevel
        iSample += nPrBlock
    return y


def generateSyncSweep(
    f_start: float = 10,
    f_stop: float = 24e3,
    fs: float = 48e3,
    k: int = 2,
) -> np.ndarray:
    """
    Generates a synchronized sine sweep.

    Args:
        f_start (float, optional): Starting frequency. Defaults to 10.
        f_stop (float, optional): Ending frequency. Defaults to 24e3.
        fs (float, optional): Sample rate. Defaults to 48e3.
        k (int, optional): Konstant the length is derived from. Defaults to 2.

    Returns:
        np.ndarray: Synchronized chirp.
    """
    n = int(np.ceil(np.log(f_stop / f_start) / f_start * k * fs))
    t_ax = np.array(range(n)) / fs
    x = np.sin(2 * np.pi * f_start * (k / f_start) * np.exp(t_ax * f_start / k))
    if n % 2 != 0:
        x = np.append(x, 0)
    return x


def generateLinearSweep(fs: float, t: float) -> np.ndarray:
    """
    Generates a linear sweep.

    Args:
        fs (float): Sample rate.
        t (float): Length in seconds.

    Returns:
        np.ndarray: Linear sweep.
    """
    # n = int(fs * t)
    # tAx = np.arange(n) * t / n
    tAx = np.linspace(0, t, int(fs * t))
    return s.chirp(tAx, 20, t, 20e3)


def _storeMonoTestVectorAsStereo(x: np.ndarray, filename: str):
    with open(filename, "w", encoding="utf8") as f:
        for sample in x:
            f.write(str(sample) + " " + str(sample) + "\n")


def _storeStereoTestVector(x: np.ndarray, filename: str):
    with open(filename, "w", encoding="utf8") as f:
        xL = x[0, :]
        xR = x[1, :]
        for i, _ in enumerate(xL):
            f.write(f"{xL[i]:.16f} {xR[i]:.16f}\n")


def generateTestVectors(t: float, fs: float) -> bool:
    """
    Generates and stores all the test vectors.

    Args:
        t (float): Length of results.
        fs (float): Sample rate.

    Returns:
        tuple: The generated test vectors.
    """
    os.makedirs(f"{FILE_DIR}/{EXPECTED_DIR}", exist_ok=True)
    os.makedirs(f"{FILE_DIR}/{OUT_DIR}", exist_ok=True)
    n = int(t * fs)
    outputPath = f"{FILE_DIR}/{EXPECTED_DIR}/"
    _impulse = generateImpulse(n)
    impulse = np.vstack((_impulse, _impulse))
    _storeStereoTestVector(impulse, outputPath + "impulse.txt")
    steppedSineL = generateBurstSine(fs, t, 10e3, 2, 0.25, 1)
    steppedSineR = generateBurstSine(fs, t, 10e3, 2, 1, 0.25)
    dynamic_alternating = np.array([steppedSineL, steppedSineR])
    _storeStereoTestVector(
        dynamic_alternating, outputPath + "dynamic_alternating.txt"
    )
    dynamic_matched = np.array([steppedSineL, steppedSineL])
    _storeStereoTestVector(dynamic_matched, outputPath + "dynamic_matched.txt")
    _syncSweep = generateSyncSweep()
    syncSweep = np.array([_syncSweep, _syncSweep])
    _storeStereoTestVector(syncSweep, outputPath + "syncSweep.txt")
    _linearSweep = generateLinearSweep(fs, 1)
    plotSpectrum(_linearSweep, fs, f"{FILE_DIR}/img/linearSweep.png")
    linearSweep = np.array([_linearSweep, _linearSweep])
    _storeStereoTestVector(linearSweep, outputPath + "linearSweep.txt")
    _white = np.random.random(n) * 2 - 1
    white = np.array([_white, _white])
    _storeStereoTestVector(white, outputPath + "whiteNoise.txt")
    _pink = cn.powerlaw_psd_gaussian(2, n)
    pink = np.array([_pink, _pink])
    _storeStereoTestVector(pink, outputPath + "pinkNoise.txt")
    wAx = np.linspace(0, n, n) * 2 * np.pi / fs
    _sin1kHz = np.sin(1e3 * wAx)
    sin1kHz = np.array([_sin1kHz, _sin1kHz])
    _storeStereoTestVector(sin1kHz, outputPath + "sin1kHz.txt")
    _sin10kHz = np.sin(1e4 * wAx)
    sin10kHz = np.array([_sin10kHz, _sin10kHz])
    _storeStereoTestVector(sin10kHz, outputPath + "sin10kHz.txt")
    _sin100Hz = np.sin(100 * wAx)
    sin100Hz = np.array([_sin100Hz, _sin100Hz])
    _storeStereoTestVector(sin100Hz, outputPath + "sin100Hz.txt")
    _dualSin100Hz10kHz = (np.sin(100 * wAx) + np.sin(1e4 * wAx)) / 2
    dualSin100Hz10kHz = np.array([_dualSin100Hz10kHz, _dualSin100Hz10kHz])
    _storeStereoTestVector(
        dualSin100Hz10kHz, outputPath + "dualSin100Hz10kHz.txt"
    )
    return True


def _buildTestProg(cppPath: str, component: str, fs: float) -> bool:
    os.makedirs(f"{FILE_DIR}/{OUT_DIR}", exist_ok=True)
    args = ["g++"]
    if platform.system() == "Darwin":
        args = ["clang++"]
    args += [
        cppPath,
        "-o",
        f"{FILE_DIR}/{OUT_DIR}/{component}_main",
        f"-I{os.path.abspath(FILE_DIR)}/..",
        f"-I{os.path.abspath(FILE_DIR)}/../lib/gcem/include",
        "--std=c++20",
        f"-DNTFX_FS={fs}",
        "-DNTFX_TESTING=1",
        "-O0",
    ]
    if platform.system() == "Windows":
        args = [
            "cl.exe",
            cppPath,
            f"/Fe{FILE_DIR}{os.sep}{OUT_DIR}{os.sep}{component}_main.exe",
            f"/I{os.path.abspath(FILE_DIR)}{os.sep}..{os.sep}",
            f"/I{os.path.abspath(FILE_DIR)}{os.sep}..{os.sep}lib{os.sep}gcem{os.sep}include",
            "/std:c++20",
            f"/DNTFX_FS={fs}",
            "/DNTFX_TESTING=1",
            "/EHsc",
        ]
    res = sp.run(
        args,
        check=False,
    )
    _updateCompileCommands(cppPath, args)
    if res.returncode:
        print(f"Build failed: {res.stdout}, {res.stderr}")
        return False
    return True


def _updateCompileCommands(cppPath: str, args: list[str]) -> bool:
    ccFile = f"{FILE_DIR}/compile_commands.json"
    ccs = []
    if os.path.exists(ccFile):
        with open(ccFile, "r", encoding="utf-8") as f:
            data = f.read()
            if not data:
                return False
            try:
                ccs = json.loads(data)
            except ValueError:
                return False
    newCc = {
        "directory": f"{FILE_DIR}/tests",
        "command": " ".join(args),
        "file": cppPath,
    }
    if newCc in ccs:
        return True
    ccs += [newCc]
    # TODO: This is a possible race condition.
    with open(ccFile, "w", encoding="utf-8") as f:
        f.write(json.dumps(ccs, indent=2))
    return True


def _runTestProg(component: str) -> int:
    res = sp.run(
        [f"{FILE_DIR}/{OUT_DIR}/{component}_main"],
        check=False,
    )
    if res.returncode < 0:
        print(f"{RED}{component}: Return code: {res.returncode}.{BLACK}")
    if res.returncode == -1:
        print(f"{RED}{component}: PROCESS HUNG UP.{BLACK}")
    if res.returncode == -11:
        print(f"{RED}{component}: SEGMENTATION FAULT.{BLACK}")
    return res.returncode


def _findAllTests() -> list[str]:
    paths = []
    allFiles = os.listdir(f"{FILE_DIR}/tests")
    for file in allFiles:
        if file.endswith("_test.cpp"):
            paths += [f"{FILE_DIR}/tests/" + file]
    return paths


def _idxToLineStyle(i: int) -> str:
    if (i // 2) % 2:
        return ":"
    return "-"


def plotImpulse(
    x: np.ndarray,
    fs: float,
    filename: str,
    legends: list | None = None,
    expectedExists: bool = True,
) -> bool:
    """
    Plots the results of an impulse response an frequency amplitude and phase
    responses.

    Args:
        x (np.ndarray): Data to plot.
        fs (float): Sample rate.
        filename (str): Name of output file.
        legends (list | None, optional): Legends of plots. Defaults to None.
    """
    # xFft = np.fft.fft(x, 2**15)
    xFft = np.fft.fft(x)
    xAbs = np.abs(xFft)
    xPhase = np.angle(xFft)
    xFftDb = 20 * np.log10(xAbs + 1e-8)
    plotFrequencyDomain(
        xFftDb,
        fs,
        f"{filename}{SEPARATOR}magnitude.png",
        legends,
        expectedExists=expectedExists,
    )
    plotFrequencyDomain(
        xPhase,
        fs,
        f"{filename}{SEPARATOR}phase.png",
        legends,
        [-(np.pi + 0.1), (np.pi + 0.1)],
        "Phase / radians",
        expectedExists,
    )
    plotTimeDomain(
        x,
        fs,
        f"{filename}{SEPARATOR}time.png",
        legends,
        expectedExists=expectedExists,
    )
    xDb = 20 * np.log10(np.abs(x) + 1e-8)
    # xDb = xDb[~np.isnan(xDb)]
    # if not xDb.size:
    #     return False
    if np.any(np.isnan(xDb)):
        return False
    plotTimeDomain(
        xDb,
        fs,
        f"{filename}{SEPARATOR}time{SEPARATOR}dB.png",
        legends,
        expectedExists=expectedExists,
        ylabel="Amplitude / dB",
        ylim=(np.max(xDb) - 60, np.max(xDb)),
    )
    return True


def plotTimeDomain(
    x: np.ndarray,
    fs: float,
    filename: str,
    legends: list | None = None,
    ylim: tuple | None = None,
    ylabel: str | None = None,
    expectedExists: bool = True,
) -> None:
    """
    Plots signal in time domain.

    Args:
        x (np.ndarray): Data to plot.
        fs (float): Sample rate.
        filename (str): Output file name.
        legends (list | None, optional): Legends to add to plot. Defaults to None.
        ylim (list | None, optional): Y axis limits. Defaults to None.
        ylabel (str | None, optional): Lable for Y axis. Defaults to None.
    """
    try:
        n = x.shape[1]
        t = 1000 * n / fs
        tAx = np.linspace(0, t, n)
        for i, v in enumerate(x):
            style = "-"
            if expectedExists:
                style = _idxToLineStyle(i)
            p.plot(tAx, v, linestyle=style)
    except IndexError:
        n = x.shape[0]
        t = 1000 * n / fs
        tAx = np.linspace(0, t, n)
        p.plot(tAx, x)
    if ylim:
        p.ylim(ylim)
    p.grid(True)
    if legends:
        p.legend(legends, loc=(1.04, 0))
    p.xlabel("Time / ms")
    p.ylabel("Amplitude / linear")
    if ylabel:
        p.ylabel(ylabel)
    p.title(
        os.path.basename(filename).replace(".png", "").replace(SEPARATOR, " ")
        + " response"
    )
    p.savefig(filename, dpi=300, bbox_inches="tight")
    p.clf()
    print(f"{BLUE}Plot stored at {filename}.{BLACK}")


def plotFrequencyDomain(
    x: np.ndarray,
    fs: float,
    filename: str,
    legends: list | None = None,
    ylim: list | None = None,
    ylabel: str | None = None,
    expectedExists: bool = True,
) -> None:
    """
    Plots signal in frequency domain.

    Args:
        x (np.ndarray): Data to plot.
        fs (float): Sample rate.
        filename (str): Output file name.
        legends (list | None, optional): Legends to add to plot. Defaults to None.
        ylim (list | None, optional): Y axis limits. Defaults to None.
        ylabel (str | None, optional): Lable for Y axis. Defaults to None.
    """
    try:
        n = x.shape[1]
        fAx = np.linspace(0, fs - fs / n, n)
        for i, v in enumerate(x):
            style = "-"
            if expectedExists:
                style = _idxToLineStyle(i)
            p.semilogx(fAx, v, linestyle=style)
    except IndexError:
        n = x.shape[0]
        fAx = np.linspace(0, fs - fs / n, n)
        p.semilogx(fAx, x)
    p.xlim((20, 20e3))
    _ylim = [-60, 10]
    if ylim:
        _ylim = ylim
    else:
        if x.min() > -60:
            _ylim[0] = x.min() * 1.1
        if x.max() > 10:
            _ylim[1] = x.max() * 1.1
        if x.max() > 40:
            _ylim = [0, x.max() * 1.1]
    p.ylim(_ylim)
    p.grid(True)
    if legends:
        p.legend(legends, loc=(1.04, 0))
    p.xlabel("Frequency / Hz")
    p.ylabel("Amplitude / dB")
    if ylabel:
        p.ylabel(ylabel)
    p.title(
        os.path.basename(filename).replace(".png", "").replace(SEPARATOR, " ")
        + " response"
    )
    p.savefig(filename, dpi=300, bbox_inches="tight")
    p.clf()
    print(f"{BLUE}Plot stored at {filename}.{BLACK}")


def plotSpectrum(
    x: np.ndarray,
    fs: float,
    filename: str,
) -> None:
    """
    Plots a spectrum of a sweep result.

    Args:
        x (np.ndarray): Sweep to plot.
        fs (float): Sample rate.
        filename (str): Path to store at.
    """
    _x = x
    if x.shape[0] < 5:
        if x.shape[0] > 2:
            _x = x[3, :]
        else:
            _x = x[0, :]
    _x[_x == 0] = 1e-12

    fig = p.figure()
    with np.errstate(divide="ignore", invalid="ignore"):
        pxx, freq, t, cax = p.specgram(_x, Fs=fs, NFFT=int(2**8 * fs / 48e3))
    fig.colorbar(cax).set_label('Intensity [dB]')
    p.grid(True)
    p.xlabel("Time / s")
    p.ylabel("Frequency / Hz")
    p.ylim((0.0, 24e3))
    p.title(
        os.path.basename(filename).replace(".png", "").replace(SEPARATOR, " ")
        + " spectrum"
    )
    p.savefig(filename, dpi=300, bbox_inches="tight")
    p.clf()
    print(f"{BLUE}Plot stored at {filename}.{BLACK}")


def plotDynamic(
    x: np.ndarray,
    fs: float,
    filename: str,
    legends: list | None = None,
    zoom: int = 1,
) -> None:
    """
    Plots a dynamic response.

    Args:
        x (np.ndarray): Data to plot.
        fs (float): Sample rate.
        filename (str): Output file name.
        legends (list | None, optional): Legends of plots. Defaults to None.
        zoom (int, optional): Zoom level. 1 for whole plot. Defaults to 1.
    """
    xDb = 20 * np.log10(np.abs(x) + 1e-8)
    minVal = -40
    if np.min(xDb) > minVal:
        minVal = np.min(xDb) - 2
    try:
        nSamples = xDb.shape[1]
        tAx = np.array(range(nSamples)) / fs
        for i, v in enumerate(xDb):
            p.plot(tAx, v, linestyle=_idxToLineStyle(i))
    except IndexError:
        nSamples = xDb.shape[0]
        tAx = np.array(range(nSamples)) / fs
        p.plot(tAx, xDb)
    if zoom == 1:
        p.xlim((0.9 * nSamples / (fs * 5), 3 * nSamples / (fs * 5)))
    p.ylim((minVal, 2))
    if zoom == 2:
        p.xlim((0.9 * 2 * nSamples / (fs * 5), 1.1 * 2 * nSamples / (fs * 5)))
        p.ylim((-1, 1))
    if legends:
        p.legend(legends, loc=(1.04, 0))
    p.grid(True)
    p.xlabel("Time / s")
    p.ylabel("Amplitude / dB")
    p.title(
        os.path.basename(filename).replace(".png", "").replace(SEPARATOR, " ")
        + " response"
    )
    p.savefig(filename, dpi=300, bbox_inches="tight")
    p.clf()
    print(f"{BLUE}Plot stored at {filename}.{BLACK}")


def plotSweeps(
    results: list[np.ndarray],
    legends: dict[str, list[str]],
    testFileName: str,
    fs: float,
    objectName: str,
    show: bool,
):
    """
    Plots a spectrum for each sweep in 'results'. File name will be genarated
    forom legends and objectName.

    Args:
        results (dict[str, list[np.ndarray]]): Data to plot.
        legends (dict[str, list[str]]): Legends to add.
        testFileName (str): Name of the test program the data came from.
        fs (float): Sample rate.
        objectName (str): Name of the specific test.
    """
    for i, sweep in enumerate(results):
        imgFile = (
            f"{FILE_DIR}/img/{testFileName}{SEPARATOR}"
            + f"{legends[objectName][i*2].split(" ")[0]}{SEPARATOR}"
            + objectName
            + ".png"
        )
        plotSpectrum(
            sweep,
            fs,
            imgFile,
        )
        if show:
            sp.run(["code", imgFile], check=False)


def _parseFiles(files: list[str], exceptedFiles: list[str]):
    results_dict = {}
    for key in STIMULI:
        results_dict[key] = []
    legends_dict = deepcopy(results_dict)
    legends = ["result left", "result right"]
    for file in files:
        info = file.split(SEPARATOR)
        if len(info) != 5:
            print(f"Bad filename: '{file}'.")
            continue
        result = _readResult(f"{FILE_DIR}/{OUT_DIR}/" + file)
        if result is None:
            print(f"'{file}' not found.")
            continue
        legends = ["result left", "result right"]
        if info[0] + SEPARATOR + info[1] + SEPARATOR + info[2] in exceptedFiles:
            excepted = _readResult(
                f"{FILE_DIR}/{EXPECTED_DIR}/{file.replace("result", "expected")}"
            )
            if excepted is not None:
                legends = [
                    "expected left",
                    "expected right",
                    "result left",
                    "reslut right",
                ]
                result = [excepted, result]
        else:
            result = [result]
        legends = [info[1] + " " + legend for legend in legends]
        stimulus = info[2]
        if stimulus not in STIMULI:
            print(f"Unknown stimulus: {stimulus}")
            continue
        results_dict[stimulus] += result
        legends_dict[stimulus] += legends
    return results_dict, legends_dict


def _readResult(path: str) -> np.ndarray | None:
    if not os.path.exists(path):
        print(f"Bad path: {path}")
        return None
    with open(path, "r", encoding="utf8") as f:
        lines = f.readlines()
    y = np.zeros([2, len(lines)])
    for i, line in enumerate(lines):
        vs = line.split(" ")
        y[0, i] = vs[0]
        y[1, i] = vs[1]
    return y


def _plotResults(
    results: dict[str, list[np.ndarray]],
    legends: dict[str, list[str]],
    testFileName: str,
    fs: float,
    expectedExists: bool,
    show: bool,
):
    os.makedirs(f"{FILE_DIR}/img", exist_ok=True)
    # if "impulse" in results and results["impulse"]:
    #     plotImpulse(
    #         np.concatenate(results["impulse"]),
    #         fs,
    #         f"{FILE_DIR}/img/{testFileName}",
    #         legends["impulse"],
    #         expectedExists=expectedExists,
    #     )

    # if "whiteNoise" in results and results["whiteNoise"]:
    #     r = results["whiteNoise"]
    #     d = np.concatenate(r) / len(r[0][0]) ** 0.5
    #     plotImpulse(
    #         d,
    #         fs,
    #         f"{FILE_DIR}/img/{testFileName}{SEPARATOR}whiteNoise",
    #         legends["whiteNoise"],
    #         expectedExists=expectedExists,
    #     )
    # if "pinkNoise" in results and results["pinkNoise"]:
    #     r = results["pinkNoise"]
    #     d = np.concatenate(r) / len(r[0][0]) ** 0.5
    #     plotImpulse(
    #         d,
    #         fs,
    #         f"{FILE_DIR}/img/{testFileName}{SEPARATOR}pinkNoise",
    #         legends["pinkNoise"],
    #         expectedExists=expectedExists,
    #     )
    stimuli = [
        "impulse",
        "whiteNoise",
        "pinkNoise",
        "sin1kHz",
        "sin10kHz",
        "sin100Hz",
        "dualSin100Hz10kHz",
    ]
    for stimulus in stimuli:
        _plotSignal(
            results,
            legends,
            stimulus,
            testFileName,
            fs,
            expectedExists,
            show,
        )
    _plotDynamic(
        results, "dynamic_alternating", testFileName, legends, fs, show
    )
    _plotDynamic(results, "dynamic_matched", testFileName, legends, fs, show)
    if "linearSweep" in results and results["linearSweep"]:
        plotSweeps(
            results["linearSweep"],
            legends,
            testFileName,
            fs,
            "linearSweep",
            show,
        )
    if "syncSweep" in results and results["syncSweep"]:
        plotSweeps(
            results["syncSweep"], legends, testFileName, fs, "syncSweep", show
        )


def _plotSignal(
    results: dict[str, list[np.ndarray]],
    legends: dict[str, list[str]],
    stimulus: str,
    testFileName: str,
    fs: float,
    expectedExists: bool,
    show: bool,
) -> bool:
    if stimulus not in results or not results[stimulus]:
        return False
    r = results[stimulus]
    rCopy = []
    maxSize = 0
    for _r in r:
        n = _r.size
        if n > maxSize:
            maxSize = n
    for _r in r:
        n = _r.size
        if n == maxSize:
            rCopy += [_r]
        else:
            expectedExists = False
    d = np.concatenate(rCopy)
    n = len(r[0][0])
    if stimulus in ["whiteNoise", "pinkNoise"]:
        d /= n**0.5
    if "sin" in stimulus or "dualSin" in stimulus:
        d /= n
    imgFileName = f"{FILE_DIR}/img/{testFileName}{SEPARATOR}{stimulus}"
    plotImpulse(
        d,
        fs,
        imgFileName,
        legends[stimulus],
        expectedExists=expectedExists,
    )
    if show:
        res = sp.run(["code", imgFileName], check=False)
    return True


def _plotDynamic(
    results: dict[str, list[np.ndarray]],
    stimulus: str,
    testFileName: str,
    legends: dict[str, list[str]],
    fs: float,
    show: bool,
) -> bool:
    if not (stimulus in results and results[stimulus]):
        return False
    try:
        data = np.concatenate(results[stimulus])
    except ValueError as e:
        print(
            f"{RED}Failed to read test result data for '{testFileName}': {e}{BLACK}"
        )
        return False
    for i in range(3):
        imgFile = f"{FILE_DIR}/img/{testFileName}{SEPARATOR}{stimulus}{SEPARATOR}{i}.png"
        plotDynamic(
            data,
            fs,
            imgFile,
            legends[stimulus],
            i,
        )
        if show:
            print("WOOP")
            sp.run(["code", imgFile], check=False)
    return True


def _readAndPlotTestResults(testFileName: str, fs: float, show: bool):
    resultFiles = _listResultFiles(testFileName)
    expectedFiles = _listExpectedFiles(testFileName)
    results, legends = _parseFiles(resultFiles, expectedFiles)
    try:
        if (
            "impulse" in results
            and results["impulse"]
            and not np.all(np.isreal(np.concatenate(results["impulse"])))
        ):
            print(f"{RED}{testFileName}: NaN in impulse.{BLACK}")
    except ValueError:
        pass
    _plotResults(results, legends, testFileName, fs, True, show)
    # _plotResults(results, legends, testFileName, fs, bool(expectedFiles), show)


def _listResultFiles(testFileName: str) -> list[str]:
    resultFiles: list[str] = []
    outFiles = os.listdir(f"{FILE_DIR}/{OUT_DIR}")
    for file in outFiles:
        if not file.endswith(f"{SEPARATOR}result.txt"):
            continue
        if not file.startswith(testFileName):
            continue
        resultFiles += [file]
    return resultFiles


def _listExpectedFiles(testFileName: str) -> list[str]:
    expectedFiles: list[str] = []
    inFiles = os.listdir(f"{FILE_DIR}/{EXPECTED_DIR}")
    for file in inFiles:
        if not file.endswith(f"{SEPARATOR}expected.txt"):
            continue
        if not file.startswith(testFileName):
            continue
        info = file.split(SEPARATOR)
        if len(info) != 5:
            print(f"Bad filename: {file}")
            continue
        expectedFiles += [info[0] + SEPARATOR + info[1] + SEPARATOR + info[2]]
    return expectedFiles


def acceptLatestResult(files: list[str], objects: list[str]) -> bool:
    """
    Approves the latest results that match a specific test program file and
    objects therein. Both args accept ["all"], which will match all files or all
    objects within a file.

    Args:
        files (list[str]): Test program files. Typically named after class under test.
        objects (list[str]): Names of objects under test.

    Returns:
        bool: True on success.
    """
    if objects and len(files) != 1:
        print(f"{RED}Only choose specific objects for a single file.{BLACK}")
        return False
    _files = []
    for file in files:
        _files.append(file.replace("_test", ""))
    if not os.path.exists(f"{FILE_DIR}/{OUT_DIR}"):
        print(
            f"{RED}No output dir found at '{FILE_DIR}/{OUT_DIR}'. Aborting approval.{BLACK}"
        )
        return False
    resultFiles = os.listdir(f"{FILE_DIR}/{OUT_DIR}")
    filesToCopy: list[str] = []
    badObj = False
    for file in resultFiles:
        if not file.endswith(f"{SEPARATOR}result.txt"):
            continue
        info = file.split(SEPARATOR)
        if len(info) != 5:
            print(f"{RED}Bad filename: {file}.{BLACK}")
            continue
        if files and files != ["all"] and info[0] not in _files:
            continue
        if objects and objects != ["all"] and info[1] not in objects:
            badObj = True
            continue
        filesToCopy += [file]
    if badObj:
        print(f"{RED}Bad object name in {objects}.{BLACK}")
    if not filesToCopy:
        print(f"{RED}No result files found.{BLACK}")
        return False
    for file in filesToCopy:
        storeFile = file.replace("result", "expected")
        with open(f"{FILE_DIR}/{OUT_DIR}/" + file, "r", encoding="utf8") as x:
            with open(
                f"{FILE_DIR}/{EXPECTED_DIR}/" + storeFile, "w", encoding="utf8"
            ) as y:
                y.write(x.read())
    print(f"{GREEN}Approved {len(filesToCopy)} tests.{BLACK}")
    return True


def clean() -> bool:
    """
    Cleans all previous test outputs.

    Returns:
        bool: True on success.
    """
    shutil.rmtree(f"{FILE_DIR}/{OUT_DIR}")
    return True


def runTests(cppPath: str, fs: float, plot: bool, show: bool) -> int:
    """
    Runs tests for a specific test program. Build the program, runs it and
    collects results.

    Args:
        path (str): Path to test program cpp file.
        fs (float): Sample rate.

    Returns:
        int: Return code of test program.
    """
    if not cppPath.endswith(".cpp"):
        if not cppPath.endswith("_test"):
            cppPath = f"{cppPath}_test"
        cppPath = f"{FILE_DIR}/tests/{cppPath}.cpp"
    if not os.path.exists(cppPath):
        print(f"File '{cppPath}' not found. Skipping test.")
        return 0
    component = (
        os.path.basename(cppPath).replace("_test", "").replace(".cpp", "")
    )
    if not _buildTestProg(cppPath, component, fs):
        return -1
    returncode = _runTestProg(component)
    if plot:
        _readAndPlotTestResults(component, fs, show)
    return returncode


def _readAggregateResults() -> dict[str, int]:
    results = {}
    path = f"{FILE_DIR}/{OUT_DIR}/results.txt"
    if not os.path.exists(path):
        return {}
    with open(path, encoding="utf8") as f:
        for line in f.readlines():
            vals = line.split(",")
            if len(vals) != 4:
                print("Bad line in results.")
                continue
            if vals[0] in results:
                print(f"Multiple results for '{vals[0]}'. Using latest.")
            results[vals[0]] = {
                "nTests": vals[1],
                "nObjects": vals[2],
                "nSuccessful": vals[3],
            }
    sums = {
        "nFiles": 0,
        "nTests": 0,
        "nObjects": 0,
        "nSuccessful": 0,
    }
    for file in results.values():
        assert isinstance(file, dict)
        sums["nFiles"] += 1
        for test, val in file.items():
            sums[test] += int(val)
    return sums


def run(args: dict):
    """
    Runs test application.

    Args:
        args (dict): Used to get 'files' and 'fs' args from command line.

    Returns:
        bool: True on success.
    """
    t = time.time()
    os.makedirs(f"{FILE_DIR}/{EXPECTED_DIR}", exist_ok=True)
    os.makedirs(f"{FILE_DIR}/{OUT_DIR}", exist_ok=True)
    clean()
    files = args["files"]
    if not files or files == ["all"]:
        files = _findAllTests()
    fs = args["fs"]
    # dur = args["duration"]
    # if not generateTestVectors(dur, fs):
    #     return False
    pool = mp.Pool()
    returncodes = pool.starmap(
        runTests,
        zip(
            files,
            repeat(fs, len(files)),
            repeat(not args["no_plot"], len(files)),
            repeat("show" in args and args["show"], len(files)),
        ),
    )
    success = True
    failedFiles = []
    for i, c in enumerate(returncodes):
        if c < 0:
            print(f"{RED}ABORT{BLACK}")
            return False
        if c != 0:
            success = False
            failedFiles += [files[i]]

    results = _readAggregateResults()
    if not results:
        return True
    print(
        f"Ran {results["nTests"]} tests "
        f"in {results["nFiles"]} programs, "
        f"{results["nSuccessful"]} succeeded "
        f"({100.0 * results["nSuccessful"] /  results["nTests"]:.2f} %). "
        f"Time elapsed: {time.time() - t:.2f} seconds."
    )
    if success:
        print("\033[32m", end="")
        st = "PASSED"
    else:
        print("\033[31m", end="")
        st = "FAILED"
    print(f"TESTS {st}")
    print("\033[0m", end="")
    if failedFiles:
        print(f"Files with failure: \n{json.dumps(failedFiles, indent=2)}")
    return success


def createParser() -> argparse.ArgumentParser:
    """
    Creates an argument parser for test program.

    Returns:
        argparse.ArgumentParser: New argument parser.
    """
    parser = argparse.ArgumentParser(
        description="Runs test on NTfx Components. Usage: 'test.py run "
        "[test file name(s)]'. '_test.cpp' can be omitted."
    )
    parser.add_argument(
        "--fs",
        type=float,
        default=48e3,
        help="Sample rate to test at. Defaults to 48000 Hz.",
    )
    parser.add_argument(
        "--duration",
        "-t",
        type=float,
        default=0.1,
        help="Duration of test in seconds. Defaults to 0.1",
    )
    parser.add_argument(
        "--no-plot",
        "--no_plot",
        "-n",
        help="Do not plot results.",
        action="store_true",
    )
    subparsers = parser.add_subparsers(dest="test_task")
    runParser = subparsers.add_parser(
        "run",
        help="Run tests. A list of names can be added to select specific tests.",
    )
    runParser.add_argument(
        "files",
        nargs="*",
        type=str,
        help="Cpp programs to run. '_test' and '.cpp' are ignored "
        "and can be omitted. If set to 'all', dir 'tests' will be searched"
        " for files ending with '_test.cpp' and those will be used. Defaults to "
        "'all'",
    )
    runParser.add_argument(
        "--show", action="store_true", help="Show plots after test."
    )
    # generateParser = subparsers.add_parser(
    #     "generate", help="Generate needed input files."
    # )
    subparsers.add_parser(
        "clean", help="Cleans all outputs from previous tests."
    )
    approveParser = subparsers.add_parser(
        "approve", help="Set selected results in output dir as new expected."
    )
    approveParser.add_argument(
        "files",
        nargs="+",
        help="Files containing tests to approve. '_test' and '.cpp' are ignored "
        "and can be omitted.",
    )
    approveParser.add_argument(
        "--objects",
        "-o",
        nargs="+",
        help="Objects to accept results for. If omitted, approve all results.",
    )
    approveParser.add_argument(
        "--fs",
        type=float,
        default=48e3,
        help="Sample rate to test at.",
    )
    return parser


def main(args: dict) -> bool:
    """
    Main function for test program.

    Args:
        args (dict): Arguments as passed in from the command line.

    Returns:
        bool: True on success.
    """
    if args["test_task"] == "generate":
        fs = args["fs"]
        t = args["duration"]
        return generateTestVectors(t, fs) is not None
    if args["test_task"] == "run":
        return run(args)
    if args["test_task"] == "clean":
        return clean()
    if args["test_task"] == "approve":
        if not acceptLatestResult(args["files"], args["objects"]):
            return False
        return run(args)
    print(f"Unknown command: '{args['test_task']}'.")
    return False


if __name__ == "__main__":
    sys.exit(not main(createParser().parse_args().__dict__))
