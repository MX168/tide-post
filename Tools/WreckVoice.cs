// One local utterance per launch. Only an intent code crosses into the game process.
using System;
using System.Globalization;
using System.Linq;
using System.Speech.Recognition;
using System.Threading;

internal static class WreckVoice
{
    const int Inspect = 10, Hint = 11, CloseCard = 12, NoRecognizer = 20, NoMicrophone = 21, NoMatch = 22;
    [STAThread]
    private static int Main(string[] args)
    {
        try
        {
            var installed = SpeechRecognitionEngine.InstalledRecognizers();
            var language = installed.FirstOrDefault(r => r.Culture.Name.Equals("zh-CN", StringComparison.OrdinalIgnoreCase))
                ?? installed.FirstOrDefault(r => r.Culture.TwoLetterISOLanguageName == "en");
            if (language == null) return NoRecognizer;
            bool zh = language.Culture.TwoLetterISOLanguageName == "zh";
            string[] inspect = zh ? new[] {"检查", "检查物品", "查看物品"} : new[] {"inspect", "inspect object"};
            string[] hint = zh ? new[] {"提示", "给我提示", "查看线索"} : new[] {"hint", "give me a hint"};
            string[] close = zh ? new[] {"收起", "收起面板", "关闭面板"} : new[] {"close", "close panel"};
            using (var recognizer = new SpeechRecognitionEngine(language))
            {
                if(args.Length==1 && args[0]=="--probe") {
                    try { recognizer.SetInputToDefaultAudioDevice(); return 0; } catch { return NoMicrophone; }
                }
                var words = new Choices(inspect.Concat(hint).Concat(close).ToArray());
                var grammar = new GrammarBuilder {Culture = language.Culture}; grammar.Append(words);
                recognizer.LoadGrammar(new Grammar(grammar));
                recognizer.InitialSilenceTimeout = TimeSpan.FromSeconds(5);
                recognizer.BabbleTimeout = TimeSpan.FromSeconds(3);
                recognizer.EndSilenceTimeout = TimeSpan.FromMilliseconds(450);
                try
                {
                    if (args.Length == 2 && args[0] == "--wave") recognizer.SetInputToWaveFile(args[1]);
                    else recognizer.SetInputToDefaultAudioDevice();
                }
                catch (Exception) { return NoMicrophone; }
                var result = recognizer.Recognize(TimeSpan.FromSeconds(7));
                if (result == null || result.Confidence < .38f) return NoMatch;
                var text = result.Text.Replace(" ", "").ToLowerInvariant();
                if (inspect.Any(x => x.Replace(" ", "") == text)) return Inspect;
                if (hint.Any(x => x.Replace(" ", "") == text)) return Hint;
                if (close.Any(x => x.Replace(" ", "") == text)) return CloseCard;
                return NoMatch;
            }
        }
        catch (InvalidOperationException) { return NoRecognizer; }
        catch (System.Runtime.InteropServices.COMException) { return NoMicrophone; }
        catch (Exception) { return NoMatch; }
    }
}
