const API_BASE = "http://localhost:8080";

function toast(message) {
    const el = document.getElementById("toast");
    if (!el) return;
    el.textContent = message;
    el.classList.remove("hidden");
    clearTimeout(toast.timer);
    toast.timer = setTimeout(() => el.classList.add("hidden"), 3200);
}

async function jsonApi(path) {
    const res = await fetch(`${API_BASE}${path}`);
    const data = await res.json();
    if (!res.ok) throw new Error(data.error || "Request failed");
    return data;
}

async function uploadPdf(path, file, fieldName = "certificate") {
    const form = new FormData();
    form.append(fieldName, file);
    const res = await fetch(`${API_BASE}${path}`, { method: "POST", body: form });
    const data = await res.json();
    if (!res.ok) throw new Error(data.error || "Upload failed");
    return data;
}

function setupDropZone(zoneId, inputId, onFile) {
    const zone = document.getElementById(zoneId);
    const input = document.getElementById(inputId);
    if (!zone || !input) return;

    zone.addEventListener("dragover", event => {
        event.preventDefault();
        zone.classList.add("dragover");
    });
    zone.addEventListener("dragleave", () => zone.classList.remove("dragover"));
    zone.addEventListener("drop", event => {
        event.preventDefault();
        zone.classList.remove("dragover");
        const file = event.dataTransfer.files[0];
        if (file) onFile(file);
    });
    input.addEventListener("change", () => {
        const file = input.files[0];
        if (file) onFile(file);
    });
}

function renderFields(containerId, cert) {
    const el = document.getElementById(containerId);
    if (!el) return;
    if (!cert) {
        el.innerHTML = `<div><span>Status</span><strong>No record extracted</strong></div>`;
        return;
    }
    const rows = [
        ["Certificate ID", cert.certID],
        ["Student", cert.studentName],
        ["University", cert.universityName],
        ["Degree", cert.degreeType],
        ["Branch", cert.major],
        ["Issue Date", cert.issueDate],
        ["GPA / Marks", cert.gpa],
    ];
    el.innerHTML = rows.map(([k, v]) => `<div><span>${escapeHtml(k)}</span><strong>${escapeHtml(v || "Unknown")}</strong></div>`).join("");
}

function publicPath(path) {
    return String(path || "").replaceAll("\\", "/");
}

function updateStepStatus(id, text, pillClass, opacity = 1.0) {
    const el = document.getElementById(id);
    const pill = document.getElementById(id + "Status");
    if (el && pill) {
        el.style.opacity = opacity;
        pill.textContent = text;
        pill.className = `pill ${pillClass}`;
    }
}

const sleep = ms => new Promise(r => setTimeout(r, ms));

async function handleIssuePdf(file) {
    const status = document.getElementById("issueStatus");
    const qr = document.getElementById("issueQr");
    const stepper = document.getElementById("stepperCard");
    
    if (stepper) {
        stepper.classList.remove("hidden");
        // Reset steps
        for (let i = 1; i <= 4; i++) {
            updateStepStatus(`step${i}`, "Waiting", "info", 0.5);
        }
    }

    status.className = "result-card";
    status.innerHTML = `<div class="status-title"><div><p class="eyebrow">Issuance status</p><h3>Processing original certificate...</h3></div><span class="pill warn">Mining</span></div><p class="muted">Extracting fields, hashing, signing, and storing on the blockchain.</p>`;
    renderFields("issueFields", null);
    qr.textContent = "Generating QR payload...";

    try {
        // Step 1: Extracting PDF
        updateStepStatus("step1", "Active", "warn", 1.0);
        await sleep(700);
        updateStepStatus("step1", "Completed", "good", 1.0);

        // Step 2: Generating Hash
        updateStepStatus("step2", "Active", "warn", 1.0);
        await sleep(700);
        updateStepStatus("step2", "Completed", "good", 1.0);

        // Step 3: Blockchain Mining
        updateStepStatus("step3", "Mining Block", "warn", 1.0);
        const data = await uploadPdf("/api/issue_pdf", file);
        updateStepStatus("step3", "Mined", "good", 1.0);

        // Step 4: Generating QR
        updateStepStatus("step4", "Generating", "warn", 1.0);
        await sleep(500);
        updateStepStatus("step4", "Generated", "good", 1.0);

        renderFields("issueFields", data.certificate);
        qr.textContent = data.qrPayload || "QR payload was not generated.";
        const generatedPdf = publicPath(data.package?.generatedPdf);
        const pdfLink = generatedPdf
            ? `<div class="actions"><a class="btn light" target="_blank" href="/${escapeHtml(generatedPdf)}">Open Generated PDF</a></div>`
            : "";
        status.className = "result-card verified";
        status.innerHTML = `<div class="status-title"><div><p class="eyebrow">Issued certificate</p><h3>Verified certificate issued successfully</h3></div><span class="pill good">Issued</span></div><p class="muted">The record is now stored in the blockchain ledger with hash, signature, and QR payload.</p>${pdfLink}`;
        toast("Certificate issued successfully.");
    } catch (err) {
        status.className = "result-card tampered";
        status.innerHTML = `<div class="status-title"><div><p class="eyebrow">Issuance blocked</p><h3>Could not issue certificate</h3></div><span class="pill bad">Review</span></div><p class="muted">${escapeHtml(err.message)}</p>`;
        qr.textContent = "No QR payload generated.";
        if (stepper) stepper.classList.add("hidden");
        toast(err.message);
    }
}

async function handleVerifyPdf(file) {
    const analysis = document.getElementById("analysisCard");
    if (analysis) {
        analysis.classList.remove("hidden");
        for (let i = 1; i <= 4; i++) {
            updateStepStatus(`analysis${i}`, "Waiting", "info", 0.5);
        }
    }

    toast("Analyzing certificate PDF...");
    try {
        // Step 1: Reading Doc
        updateStepStatus("analysis1", "Active", "warn", 1.0);
        await sleep(600);
        updateStepStatus("analysis1", "Completed", "good", 1.0);

        // Step 2: Extracting QR
        updateStepStatus("analysis2", "Active", "warn", 1.0);
        await sleep(600);
        updateStepStatus("analysis2", "Completed", "good", 1.0);

        // Step 3: Querying Blockchain
        updateStepStatus("analysis3", "Active", "warn", 1.0);
        await sleep(600);
        updateStepStatus("analysis3", "Completed", "good", 1.0);

        // Step 4: Compare Fingerprints
        updateStepStatus("analysis4", "Analyzing", "warn", 1.0);
        const data = await uploadPdf("/api/verify_pdf", file);
        updateStepStatus("analysis4", "Completed", "good", 1.0);
        await sleep(400);

        sessionStorage.setItem("credsure:lastResult", JSON.stringify(data));
        window.location.href = "result.html";
    } catch (err) {
        sessionStorage.setItem("credsure:lastResult", JSON.stringify({
            authentic: false,
            decision: "Verification failed",
            riskScore: 100,
            error: err.message,
            tamperedFields: [],
        }));
        window.location.href = "result.html";
    }
}


async function handleResumeUpload(file) {
    const status = document.getElementById("resumeStatus");
    const claims = document.getElementById("resumeClaims");
    const checks = document.getElementById("resumeChecks");
    if (!status) return;

    status.className = "result-card";
    status.innerHTML = `<div class="status-title"><div><p class="eyebrow">Resume analysis</p><h3>Checking credential claims...</h3></div><span class="pill warn">Analyzing</span></div><p class="muted">Extracting resume text and matching certificate IDs against the blockchain ledger.</p>`;
    if (claims) claims.innerHTML = "";
    if (checks) checks.innerHTML = "";

    try {
        const data = await uploadPdf("/api/analyze_resume", file, "resume");
        renderResumeAnalysis(data);
        toast(data.fraudRisk === "Low" ? "Resume credentials look consistent." : "Resume needs credential review.");
    } catch (err) {
        status.className = "result-card tampered";
        status.innerHTML = `<div class="status-title"><div><p class="eyebrow">Resume analysis failed</p><h3>Could not analyze resume</h3></div><span class="pill bad">Error</span></div><p class="muted">${escapeHtml(err.message)}</p>`;
        toast(err.message);
    }
}

function renderResumeAnalysis(data) {
    const status = document.getElementById("resumeStatus");
    const claims = document.getElementById("resumeClaims");
    const checks = document.getElementById("resumeChecks");
    const highRisk = data.fraudRisk === "High";
    const mediumRisk = data.fraudRisk === "Medium";

    status.className = `result-card ${highRisk || mediumRisk ? "tampered" : "verified"}`;
    status.innerHTML = `
        <div class="status-title">
            <div>
                <p class="eyebrow">Resume fraud risk</p>
                <h3>${escapeHtml(data.summary || "Resume analyzed")}</h3>
            </div>
            <div class="score ${highRisk || mediumRisk ? "bad" : ""}">${Math.round(data.trustScore || 0)}</div>
        </div>
        <div class="kv">
            <div><span>Fraud Risk</span><strong>${escapeHtml(data.fraudRisk || "Unknown")}</strong></div>
            <div><span>Credential IDs</span><strong>${escapeHtml((data.claims?.certificateIDs || []).length)}</strong></div>
            <div><span>Verified Credentials</span><strong>${escapeHtml(data.verifiedCredentials || 0)}</strong></div>
            <div><span>Analyzed At</span><strong>${escapeHtml(data.analyzedAt || "")}</strong></div>
        </div>
    `;

    if (claims) {
        const suspicious = data.suspiciousClaims || [];
        claims.innerHTML = suspicious.length
            ? suspicious.map(item => `<div class="evidence"><strong>Suspicious Claim</strong><p class="muted">${escapeHtml(item)}</p></div>`).join("")
            : `<div class="evidence"><strong>No suspicious claims found</strong><p class="muted">The resume claims that could be checked matched the blockchain ledger.</p></div>`;
    }

    if (checks) {
        const credentialChecks = data.credentialChecks || [];
        checks.innerHTML = credentialChecks.length
            ? credentialChecks.map(item => `
                <article class="record">
                    <div>
                        <strong>${escapeHtml(item.certID)} - ${escapeHtml(item.status)}</strong>
                        <small>${escapeHtml(item.issuerName || "Unknown issuer")} / ${escapeHtml(item.degreeType || "Credential")} / ${escapeHtml(item.major || "General")}</small>
                        <small>${escapeHtml((item.issues || []).join(" | ") || "Blockchain record matched resume claim")}</small>
                    </div>
                    <span class="pill ${item.status === "VERIFIED" ? "good" : "bad"}">${escapeHtml(item.status)}</span>
                </article>
            `).join("")
            : `<article class="record"><div><strong>No certificate IDs detected</strong><small>Add CredSure certificate IDs to make resume claims directly verifiable.</small></div><span class="pill warn">Review</span></article>`;
    }
}

function renderResultPage() {
    const root = document.getElementById("resultRoot");
    if (!root) return;
    const data = JSON.parse(sessionStorage.getItem("credsure:lastResult") || "null");
    if (!data) {
        root.innerHTML = `<div class="result-card"><h2>No verification result found.</h2><p class="muted">Upload a certificate from the verification portal.</p><div class="actions"><a class="btn primary" href="verify.html">Verify Certificate</a></div></div>`;
        return;
    }

    const verified = data.authentic;
    const cert = data.extracted || {};
    const evidence = parseEvidence(data.fieldDifferences || data.tamperedFields || []);
    root.innerHTML = `
        <div class="section-head">
            <div>
                <p class="eyebrow">Verification result</p>
                <h2>${verified ? "Certificate verified." : "Tamper detected."}</h2>
            </div>
            <a class="btn light" href="verify.html">Verify Another</a>
        </div>
        <div class="grid-2">
            <section class="result-card ${verified ? "verified" : "tampered"}">
                <div class="status-title">
                    <div>
                        <p class="eyebrow">${verified ? "Authentic" : "Forensic alert"}</p>
                        <h3>${escapeHtml(data.decision || (verified ? "Blockchain record matched." : "The uploaded PDF failed verification."))}</h3>
                    </div>
                    <div class="score ${verified ? "" : "bad"}">${verified ? "99" : Math.round(data.riskScore || 100)}</div>
                </div>
                <div class="kv">
                    <div><span>Certificate ID</span><strong>${escapeHtml(cert.certID || "Unknown")}</strong></div>
                    <div><span>Student</span><strong>${escapeHtml(cert.studentName || "Unknown")}</strong></div>
                    <div><span>Issuer</span><strong>${escapeHtml(cert.universityName || "Unknown")}</strong></div>
                    <div><span>Verification ID</span><strong>${escapeHtml(data.verificationId || "Generated")}</strong></div>
                    <div><span>Blockchain</span><strong>${data.blockchainValid ? "Valid" : "Failed"}</strong></div>
                    <div><span>Document Hash</span><strong>${data.hashMatched ? "Matched" : "Failed"}</strong></div>
                    <div><span>Signature</span><strong>${data.signatureValid ? "Valid" : "Failed"}</strong></div>
                    <div><span>QR Payload</span><strong>${data.qrPayloadMatched ? "Matched" : "Mismatch"}</strong></div>
                    <div><span>Timestamp</span><strong>${escapeHtml(data.detectionTime || new Date().toLocaleString())}</strong></div>
                </div>
            </section>
            <section class="card">
                <h3>${verified ? "Trust Evidence" : "Tamper Localization"}</h3>
                <div class="evidence-list">
                    ${verified ? verifiedEvidence() : tamperEvidence(evidence, data.error, data)}
                </div>
            </section>
        </div>
    `;
}

function verifiedEvidence() {
    return `
        <div class="evidence"><strong>Blockchain matched</strong><p class="muted">The certificate ID resolved to an issued blockchain record.</p></div>
        <div class="evidence"><strong>Document fingerprint matched</strong><p class="muted">The extracted certificate fields produced the expected SHA-256 hash.</p></div>
        <div class="evidence"><strong>Issuer signature valid</strong><p class="muted">The certificate signature matched the trusted issuer record.</p></div>
    `;
}

function tamperEvidence(evidence, error, data = {}) {
    if (error) {
        return `<div class="evidence"><strong>Verification error</strong><p class="muted">${escapeHtml(error)}</p></div>`;
    }
    const items = evidence.map(item => `
        <div class="evidence">
            <strong>${escapeHtml(item.field)}</strong>
            <div class="diff">
                <div><span>Original</span>${escapeHtml(item.original)}</div>
                <div><span>Modified</span>${escapeHtml(item.uploaded)}</div>
            </div>
        </div>
    `);
    if (!data.qrPayloadMatched) {
        items.push(`<div class="evidence"><strong>QR Payload Mismatch</strong><p class="muted">The QR payload does not match the uploaded document fingerprint and blockchain certificate record.</p></div>`);
    }
    if (!items.length) {
        items.push(`<div class="evidence"><strong>Mismatch detected</strong><p class="muted">The C++ engine reported a verification failure. See generated forensic report for details.</p></div>`);
    }
    return items.join("");
}

function parseEvidence(lines) {
    return lines.map(line => {
        if (typeof line === "object" && line !== null) {
            return {
                field: line.fieldName || "Modified field",
                original: line.originalValue || "Blockchain value",
                uploaded: line.modifiedValue || "Uploaded PDF value",
            };
        }
        const field = line.split("|")[0].trim();
        const original = (line.match(/Original:\s*(.*?)\s*\|\s*Uploaded:/) || [])[1] || "Blockchain value";
        const uploaded = (line.match(/Uploaded:\s*(.*)$/) || [])[1] || "Uploaded PDF value";
        return { field, original, uploaded };
    });
}

async function renderAudit() {
    const statCertificates = document.getElementById("statCertificates");
    if (!statCertificates) return;
    const [stats, certs, activity] = await Promise.all([
        jsonApi("/api/analytics"),
        jsonApi("/api/certificates"),
        jsonApi("/api/activity"),
    ]);
    document.getElementById("statCertificates").textContent = stats.total_certificates || 0;
    document.getElementById("statIssued").textContent = stats.issued_events || 0;
    document.getElementById("statFraud").textContent = stats.fraud_events || 0;
    document.getElementById("statHealth").textContent = stats.health_score || 100;
    renderLedger(certs.certificates || []);
    renderActivity(activity.logs || []);
}

function renderLedger(certs) {
    const list = document.getElementById("ledgerList");
    if (!list) return;
    if (!certs.length) {
        list.innerHTML = `<article class="record"><strong>No issued certificates yet</strong><small>University uploads will appear here.</small></article>`;
        return;
    }
    list.innerHTML = certs.reverse().map(cert => `
        <article class="record">
            <div><strong>${escapeHtml(cert.certID)} - ${escapeHtml(cert.studentName)}</strong><small>${escapeHtml(cert.universityName)} / ${escapeHtml(cert.degreeType)} / ${escapeHtml(cert.major)} / GPA ${escapeHtml(cert.gpa)}</small><small>SHA-256 ${escapeHtml((cert.pdfHash || "").slice(0, 32))}...</small></div>
            <span class="pill good">Mined</span>
        </article>
    `).join("");
}

function renderActivity(logs) {
    const list = document.getElementById("auditList");
    if (!list) return;
    if (!logs.length) {
        list.innerHTML = `<article class="audit-item"><strong>No audit events yet</strong><small>Issuance and verification activity will appear here.</small></article>`;
        return;
    }
    list.innerHTML = logs.reverse().map(log => {
        const parts = log.split("|");
        const title = parts.length >= 4 ? `${parts[2]} - ${parts[3]}` : "Audit Event";
        const tone = log.includes("|TAMPERED|") ? "bad" : "good";
        return `<article class="audit-item"><strong>${escapeHtml(title)} <span class="pill ${tone}">${tone === "bad" ? "Alert" : "OK"}</span></strong><small>${escapeHtml(log)}</small></article>`;
    }).join("");
}

function escapeHtml(value) {
    return String(value ?? "")
        .replaceAll("&", "&amp;")
        .replaceAll("<", "&lt;")
        .replaceAll(">", "&gt;")
        .replaceAll('"', "&quot;")
        .replaceAll("'", "&#039;");
}

document.addEventListener("DOMContentLoaded", () => {
    setupDropZone("issueDrop", "issuePdf", handleIssuePdf);
    setupDropZone("verifyDrop", "verifyPdf", handleVerifyPdf);
    setupDropZone("resumeDrop", "resumeFile", handleResumeUpload);
    renderResultPage();
    renderAudit().catch(err => toast(err.message));
    const refresh = document.getElementById("refreshAudit");
    if (refresh) refresh.addEventListener("click", () => renderAudit().catch(err => toast(err.message)));
});
