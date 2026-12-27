import os
import struct
import sys
import tempfile
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


def _closeToColour(pixelBytes, offset, colourTuple, tolerance = 10):
    return all(abs(pixelBytes[offset + i] - colourTuple[i]) <= tolerance for i in range(4))


class CppTextureFileTest(BaseUnitTest):
    """
    Tests for :class:`CppTextureFile` -- the `Compressonator`_-backed engine behind the pure-Python
    :class:`TextureFile` (see test_TextureFile.py for the Pillow-facing behaviour layered on top).
    Exercises the raw RGBA8 buffer directly, without going through a real ``.dds`` file where a test
    doesn't need to
    """

    def setUp(self):
        super().setUp()
        self._tmpFiles = []

    def tearDown(self):
        for path in self._tmpFiles:
            if (os.path.isfile(path)):
                os.remove(path)
        super().tearDown()

    def _tmpPath(self, name):
        path = os.path.join(tempfile.gettempdir(), name)
        self._tmpFiles.append(path)
        if (os.path.isfile(path)):
            os.remove(path)
        return path

    # ================================================
    # ================ open ==========================

    def test_open_missingFile_hasImageFalse(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_missing.dds"))
        tf.open()
        self.assertFalse(tf.hasImage)
        self.assertEqual(tf.getPixels(), b"")

    # ================================================
    # ========== getPixels/setPixels/getPixel/setPixel

    def test_setPixels_thenGetPixels_roundTrips(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_pixels.dds"))
        data = bytes([10, 20, 30, 40] * 4)  # 2x2
        tf.setPixels(data, 2, 2)
        self.assertEqual(tf.getPixels(), data)
        self.assertEqual(tf.width, 2)
        self.assertEqual(tf.height, 2)

    def test_getPixel_setPixel_singlePixel(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_singlepixel.dds"))
        tf.setPixels(bytes([0, 0, 0, 0] * 4), 2, 2)

        tf.setPixel(1, 0, FRB.Colour(9, 8, 7, 6))
        px = tf.getPixel(1, 0)
        self.assertEqual((px.red, px.green, px.blue, px.alpha), (9, 8, 7, 6))

        # untouched pixel stays as it was
        other = tf.getPixel(0, 0)
        self.assertEqual((other.red, other.green, other.blue, other.alpha), (0, 0, 0, 0))

    # ================================================
    # ================ gamma =========================

    def test_gamma_defaultsToNone(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_gamma_default.dds"))
        self.assertIsNone(tf.gamma)

    def test_gamma_settable(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_gamma_set.dds"))
        tf.gamma = 2.2
        self.assertAlmostEqual(tf.gamma, 2.2, places = 5)
        tf.gamma = None
        self.assertIsNone(tf.gamma)

    # ========== shaderChannel

    def test_shaderChannel_notSrgb_isTheBytes(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_shader_plain.dds"))
        tf.setPixels(bytes([250, 128, 7, 200, 16, 0, 255, 1]), 2, 1)
        self.assertEqual(tf.shaderChannel(0), bytes([250, 16]))
        self.assertEqual(tf.shaderChannel(3), bytes([200, 1]))

    def test_shaderChannel_srgb_decodesColourChannelsOnly(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_shader_srgb.dds"))
        tf.setPixels(bytes([250, 250, 0, 250]), 1, 1)
        tf.gamma = 2.2

        # 250 decodes to 243.6: a code truncates it, a value rounds it; alpha is never decoded
        self.assertEqual(tf.shaderChannel(0), bytes([243]))
        self.assertEqual(tf.shaderChannel(1, False), bytes([244]))
        self.assertEqual(tf.shaderChannel(2), bytes([0]))
        self.assertEqual(tf.shaderChannel(3), bytes([250]))

    def test_open_bgraDx10File_pixelsSwappedAndSrgbKept(self):
        """32-bit BGRA under a DX10 header, which Compressonator refuses to load: a WuWa shade ramp"""
        pixels = bytes([10, 20, 30, 0, 40, 50, 60, 255])           # two texels, stored B, G, R, A
        for dxgiFormat, gamma in ((87, None), (91, 1 / 2.2)):
            header = struct.pack("<4s7I44x", b"DDS ", 124, 0x2100F, 1, 2, 8, 1, 1) + struct.pack("<2I4s5I", 32, 4, b"DX10", 0, 0, 0, 0, 0)
            header += struct.pack("<5I", 0x1000, 0, 0, 0, 0) + struct.pack("<5I", dxgiFormat, 3, 0, 1, 0)
            path = self._tmpPath(f"cpp_texturefile_bgra{dxgiFormat}.dds")
            with open(path, "wb") as f:
                f.write(header + pixels)
            tf = FRB.CppTextureFile(path)
            tf.open()
            self.assertEqual((tf.width, tf.height), (2, 1))
            self.assertEqual(tf.getPixels(), bytes([30, 20, 10, 0, 60, 50, 40, 255]))
            self.assertEqual(tf.gamma, gamma)

    def test_shaderChannel_pastAlpha_raises(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_shader_bad.dds"))
        tf.setPixels(bytes([0, 0, 0, 0]), 1, 1)
        with self.assertRaises(IndexError):
            tf.shaderChannel(4)

    # ================================================
    # ================ save/open round trip ==========

    def test_save_thenOpen_roundTripsDimensionsAndPixels(self):
        outPath = self._tmpPath("cpp_texturefile_roundtrip.dds")
        tf = FRB.CppTextureFile(outPath)
        tf.setPixels(bytes([50, 60, 70, 255] * (4 * 4)), 4, 4)
        tf.save()

        self.assertTrue(os.path.isfile(outPath))

        tf2 = FRB.CppTextureFile(outPath)
        tf2.open()
        self.assertTrue(tf2.hasImage)
        self.assertEqual((tf2.width, tf2.height), (4, 4))
        pixels = tf2.getPixels()
        self.assertTrue(_closeToColour(pixels, 0, (50, 60, 70, 255)))

    def test_save_appliesGammaBeforeEncoding(self):
        # RGB should change, alpha should not -- same contract as GammaFilter/CorrectGamma
        outPathNoGamma = self._tmpPath("cpp_texturefile_nogamma.dds")
        tfNoGamma = FRB.CppTextureFile(outPathNoGamma)
        tfNoGamma.setPixels(bytes([100, 100, 100, 128] * (2 * 2)), 2, 2)
        tfNoGamma.save()

        outPathGamma = self._tmpPath("cpp_texturefile_withgamma.dds")
        tfGamma = FRB.CppTextureFile(outPathGamma)
        tfGamma.setPixels(bytes([100, 100, 100, 128] * (2 * 2)), 2, 2)
        tfGamma.gamma = 2.2
        tfGamma.save()

        resultNoGamma = FRB.CppTextureFile(outPathNoGamma)
        resultNoGamma.open()
        resultGamma = FRB.CppTextureFile(outPathGamma)
        resultGamma.open()

        pxNoGamma = resultNoGamma.getPixels()
        pxGamma = resultGamma.getPixels()

        self.assertNotEqual(pxNoGamma[0], pxGamma[0], "gamma correction should have changed the red channel")
        self.assertTrue(_closeToColour(pxGamma, 0, (pxGamma[0], pxGamma[1], pxGamma[2], 128)), "alpha should be untouched by gamma correction")

    # ================================================
    # ================ saveAs ========================

    def test_saveAs_png_writesFileAndLeavesSrcAlone(self):
        srcPath = self._tmpPath("cpp_texturefile_saveas_src.dds")
        tf = FRB.CppTextureFile(srcPath)
        tf.setPixels(bytes([10, 20, 30, 255] * (4 * 4)), 4, 4)
        tf.save()

        pngPath = self._tmpPath("cpp_texturefile_saveas_out.png")
        self.assertTrue(tf.saveAs(pngPath))
        self.assertTrue(os.path.isfile(pngPath))

        # saveAs must not repoint the texture at its destination
        self.assertEqual(tf.src, srcPath)

    def test_saveAs_png_isARealPng(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_saveas_magic_src.dds"))
        tf.setPixels(bytes([1, 2, 3, 255] * (2 * 2)), 2, 2)

        pngPath = self._tmpPath("cpp_texturefile_saveas_magic.png")
        self.assertTrue(tf.saveAs(pngPath))

        with open(pngPath, "rb") as f:
            self.assertEqual(f.read(8), b"\x89PNG\r\n\x1a\n", "should be written with a real PNG signature")

    def test_saveAs_png_isLosslessUnlikeTheDdsPath(self):
        # the whole point of exporting to .png: no BCn block compression in the way, so the pixels
        # come back exactly, not merely close
        pixels = bytes([13, 57, 201, 255] * (4 * 4))
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_saveas_lossless_src.dds"))
        tf.setPixels(pixels, 4, 4)

        pngPath = self._tmpPath("cpp_texturefile_saveas_lossless.png")
        self.assertTrue(tf.saveAs(pngPath))

        result = FRB.CppTextureFile(pngPath)
        result.open()
        self.assertTrue(result.hasImage)
        self.assertEqual((result.width, result.height), (4, 4))
        self.assertEqual(result.getPixels(), pixels)

    def test_saveAs_doesNotApplyGamma(self):
        # unlike save(), which gamma-corrects destructively in place
        pixels = bytes([100, 100, 100, 128] * (2 * 2))
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_saveas_gamma_src.dds"))
        tf.setPixels(pixels, 2, 2)
        tf.gamma = 2.2

        pngPath = self._tmpPath("cpp_texturefile_saveas_gamma.png")
        self.assertTrue(tf.saveAs(pngPath))

        self.assertEqual(tf.getPixels(), pixels, "saveAs must not mutate the pixel buffer")

        result = FRB.CppTextureFile(pngPath)
        result.open()
        self.assertEqual(result.getPixels(), pixels, "saveAs must not gamma-correct what it writes")

    def test_saveAs_dds_stillCompresses(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_saveas_dds_src.dds"))
        tf.setPixels(bytes([50, 60, 70, 255] * (4 * 4)), 4, 4)

        ddsPath = self._tmpPath("cpp_texturefile_saveas_dds_out.dds")
        self.assertTrue(tf.saveAs(ddsPath))

        result = FRB.CppTextureFile(ddsPath)
        result.open()
        self.assertTrue(result.hasImage)
        self.assertEqual((result.width, result.height), (4, 4))
        self.assertTrue(_closeToColour(result.getPixels(), 0, (50, 60, 70, 255)))

    def test_saveAs_nothingLoaded_returnsFalse(self):
        tf = FRB.CppTextureFile(self._tmpPath("cpp_texturefile_saveas_empty.dds"))
        pngPath = self._tmpPath("cpp_texturefile_saveas_empty.png")

        self.assertFalse(tf.saveAs(pngPath))
        self.assertFalse(os.path.isfile(pngPath))

    def test_save_preservesOriginalFormatOnReSave(self):
        # A texture opened from an existing file remembers its compressed format and re-encodes to
        # it on save, rather than always falling back to CppTextureFile.DefaultFormat.
        outPath = self._tmpPath("cpp_texturefile_format_preserve.dds")
        tf = FRB.CppTextureFile(outPath)
        tf.setPixels(bytes([1, 2, 3, 4] * (2 * 2)), 2, 2)
        tf.save()

        reopened = FRB.CppTextureFile(outPath)
        reopened.open()
        reopened.setPixels(bytes([5, 6, 7, 8] * (2 * 2)), 2, 2)
        reopened.save()  # should not raise, and should still be a valid, openable .dds

        final = FRB.CppTextureFile(outPath)
        final.open()
        self.assertTrue(final.hasImage)
        self.assertTrue(_closeToColour(final.getPixels(), 0, (5, 6, 7, 8)))
