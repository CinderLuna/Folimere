param(
    [ValidateRange(1, 10000)][int]$Paragraphs = 2000,
    [string]$OutputPath = "$PSScriptRoot/../fixtures/manuscript.html"
)
$builder = [System.Text.StringBuilder]::new()
[void]$builder.AppendLine('<!doctype html><html><head><meta charset="utf-8"></head><body>')
for ($index = 1; $index -le $Paragraphs; $index++) {
    if (($index - 1) % 50 -eq 0) { [void]$builder.AppendLine("<h2>Chapter $([int](($index - 1) / 50) + 1)</h2>") }
    [void]$builder.AppendLine("<p>Passage ${index}. The train followed the river through the valley. Mira opened her notebook and considered the letter again. Every town offered another possible beginning, but she kept returning to the same unfinished sentence. <em>Perhaps tomorrow</em>, she wrote, then crossed nothing out. The windows reflected a <strong>pale evening sky</strong>, and somewhere beyond the hills a bell began to ring.</p>")
    if ($index % 100 -eq 0) {
        [void]$builder.AppendLine('<p>Unicode sample: Café — naïve; नमस्ते दुनिया; 日本語の文章; مرحبا بالعالم; 🌙. Synthetic fixture, not an input-method or language-correctness test.</p>')
    }
}
[void]$builder.AppendLine('</body></html>')
$resolved = [System.IO.Path]::GetFullPath($OutputPath)
[System.IO.Directory]::CreateDirectory([System.IO.Path]::GetDirectoryName($resolved)) | Out-Null
[System.IO.File]::WriteAllText($resolved, $builder.ToString(), [System.Text.UTF8Encoding]::new($false))
Write-Output $resolved
